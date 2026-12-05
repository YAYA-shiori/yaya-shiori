/*
 * multi_load made VMs, each driven by its own thread, EVAL (run-time parse) at the same time.
 * It checks that VMs do not share mutable state through the process-wide data
 * (the cell name table, strings copied by several VMs, ...). The result of every request is compared with
 * the expected value, not only "did not crash".
 *
 *   cl /nologo /MT multi_parse.c user32.lib        (32bit yaya.dll: use the VC6 cl)
 *   multi_parse <yaya.dll> <dir> [threads=8] [iterations=1500] [names=40] [mode=0] [sync=0]
 *     mode 0: common names + new names   1: common names only   2: new names only
 *     sync 1: every thread enters the request at the same moment (spin barrier. threads <= CPU cores)
 *   dir: a ghost dir whose request EVALs "?? expr" (see run_multi_parse.ps1)
 *
 * multi_load itself is not thread safe (it touches the global vm table), so the VMs are created
 * one by one on the main thread.
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

typedef long    (__cdecl *MLOAD_T)(HGLOBAL, long);
typedef BOOL    (__cdecl *MUNLOAD_T)(long);
typedef HGLOBAL (__cdecl *MREQ_T)(long, HGLOBAL, long*);

static MLOAD_T   g_load;
static MUNLOAD_T g_unload;
static MREQ_T    g_req;
static HANDLE    g_go;
static int       g_iters;
static int       g_names;
static int       g_mode;
static volatile LONG g_fail;
static volatile LONG g_done;

typedef struct { int t; long id; } ARG;

static int g_sync;
static int g_nthreads;
static volatile LONG g_barrier_count;
static volatile LONG g_barrier_gen;

/* all threads leave together, so every VM enters the request at the same moment */
static void barrier(void)
{
	LONG gen = g_barrier_gen;
	if (InterlockedIncrement(&g_barrier_count) == g_nthreads) {
		g_barrier_count = 0;
		InterlockedIncrement(&g_barrier_gen);
	}
	else {
		while (g_barrier_gen == gen) { }
	}
}

static DWORD WINAPI worker(LPVOID p)
{
	ARG *a = (ARG*)p;
	char *buf = (char*)malloc(64 * 1024);
	int i, k;
	WaitForSingleObject(g_go, INFINITE);
	for (i = 0; i < g_iters; i++) {
		char *s = buf;
		long len;
		HGLOBAL h, r;
		char expect[64];
		char got[64];
		int base = a->t * 100000 + i;
		int sum;
		s += sprintf(s, "?? ");
		for (k = 0; k < g_names; k++) {
			if (g_mode != 2) s += sprintf(s, "_cm%d = %d\n", k, k);                        /* names common to all threads */
			if (g_mode != 1) s += sprintf(s, "_un_%d_%d_%d = %d\n", a->t, i, k, k + a->t);  /* names new in this iteration */
		}
		if (g_mode == 1) {
			s += sprintf(s, "_cm0 + _cm%d + %d", g_names - 1, base);
			sum = (g_names - 1) + base;
		}
		else if (g_mode == 2) {
			s += sprintf(s, "_un_%d_%d_0 + _un_%d_%d_%d + %d", a->t, i, a->t, i, g_names - 1, base);
			sum = a->t + (g_names - 1 + a->t) + base;
		}
		else {
			s += sprintf(s, "_cm0 + _cm%d + _un_%d_%d_0 + _un_%d_%d_%d + %d",
				g_names - 1, a->t, i, a->t, i, g_names - 1, base);
			sum = (g_names - 1) + a->t + (g_names - 1 + a->t) + base;
		}
		sprintf(expect, "!! %d", sum);
		len = (long)strlen(buf);
		h = GlobalAlloc(GMEM_FIXED, len + 1);
		memcpy(h, buf, len + 1);
		if (g_sync) barrier();
		r = g_req(a->id, h, &len);
		if (!r) {
			LONG n = InterlockedIncrement(&g_fail);
			if (n <= 5) printf("thread %d iter %d: NULL response\n", a->t, i);
			continue;
		}
		if (len >= (long)sizeof(got)) len = (long)sizeof(got) - 1;
		memcpy(got, r, len); got[len] = 0;
		GlobalFree(r);
		if (strcmp(got, expect) != 0) {
			LONG n = InterlockedIncrement(&g_fail);
			if (n == 1) {
				FILE *ff = fopen("fail_req.txt", "wb");
				if (ff) { fwrite(buf, 1, strlen(buf), ff); fclose(ff); }
			}
			if (n <= 5) printf("thread %d iter %d: expected '%s' got '%s'\n", a->t, i, expect, got);
		}
	}
	free(buf);
	InterlockedIncrement(&g_done);
	return 0;
}

int main(int argc, char **argv)
{
	HMODULE dll;
	int threads = 8, i;
	HANDLE th[64];
	ARG args[64];
	char dir[MAX_PATH + 4];
	DWORD t0;

	if (argc < 3) { printf("usage: mparse2 dll dir [threads] [iterations] [names] [mode]\n"); return 2; }
	if (argc > 3) threads = atoi(argv[3]);
	g_iters = argc > 4 ? atoi(argv[4]) : 1500;
	g_names = argc > 5 ? atoi(argv[5]) : 40;
	g_mode = argc > 6 ? atoi(argv[6]) : 0;
	g_sync = argc > 7 ? atoi(argv[7]) : 0;
	if (threads > 64) threads = 64;
	g_nthreads = threads;

	dll = LoadLibraryA(argv[1]);
	if (!dll) { printf("LoadLibrary failed %lu\n", GetLastError()); return 2; }
	g_load = (MLOAD_T)GetProcAddress(dll, "multi_load");
	g_unload = (MUNLOAD_T)GetProcAddress(dll, "multi_unload");
	g_req = (MREQ_T)GetProcAddress(dll, "multi_request");
	if (!g_load || !g_unload || !g_req) { printf("GetProcAddress failed\n"); return 2; }

	strcpy(dir, argv[2]);
	if (dir[strlen(dir) - 1] != '\\') strcat(dir, "\\");
	for (i = 0; i < threads; i++) {
		long len = (long)strlen(dir);
		HGLOBAL h = GlobalAlloc(GMEM_FIXED, len + 1);
		memcpy(h, dir, len + 1);
		args[i].t = i + 1;
		args[i].id = g_load(h, len);	/* h is freed by the DLL */
		if (args[i].id <= 0) { printf("multi_load failed\n"); return 2; }
	}

	g_go = CreateEventA(NULL, TRUE, FALSE, NULL);
	for (i = 0; i < threads; i++) {
		th[i] = CreateThread(NULL, 0, worker, &args[i], 0, NULL);
	}
	Sleep(200);
	t0 = GetTickCount();
	SetEvent(g_go);
	WaitForMultipleObjects(threads, th, TRUE, 600000);
	printf("threads=%d iterations=%d names/iter=%d mode=%d elapsed=%lu ms done=%ld failures=%ld\n",
		threads, g_iters, g_names * (g_mode ? 1 : 2), g_mode, GetTickCount() - t0, (long)g_done, (long)g_fail);
	for (i = 0; i < threads; i++) g_unload(args[i].id);
	FreeLibrary(dll);
	if (g_fail || g_done != threads) { printf("FAIL\n"); return 1; }
	printf("OK\n");
	return 0;
}
