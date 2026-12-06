/*
 * 총점 기준 보간 탐색 vs 이진 탐색, 색인 검색의 색인표 크기(m)별 성능 분석
 *
 * 빌드: gcc -O2 -Wall -Wextra -o search_analysis search_analysis.c
 * 실행: ./search_analysis [CSV 경로]
 *
 * 비교 횟수 기준 (세 방법 공통): 검색 키와 데이터(또는 색인표) 값의 비교 1회 = 1회.
 *   - 이진 탐색  : 반복마다 key와 a[mid] 비교 1회
 *   - 보간 탐색  : 시작 시 key와 a[lo], a[hi] 비교 2회, 이후 반복마다 key와 a[pos] 비교 1회
 *                  (비교 결과로 구간 경계의 대소 관계를 알 수 있으므로 경계를 다시 비교하지 않는다)
 *   - 동명(동점) : 일치 위치를 찾은 뒤 좌우 이웃과 비교해 동일한 총점을 모두 찾는다 (이진·보간 공통).
 *                  끝을 확인하는 비교도 센다. 찾은 위치와 무관하게 비용이 같아 두 방법에 동일하게 더해진다.
 *   - 색인 검색  : 색인표 순차 비교 + 구간 내부 순차 비교 + 일치 이후 같은 총점 확인 비교
 * 실행시간: 키 목록을 반복 검색한 배치의 1회당 평균을 9번 측정한 중앙값(ns).
 * CSV 읽기, 총점 계산, 정렬, 결과 출력, 색인표 생성은 검색 비교 횟수에 포함하지 않는다
 * (색인표 생성은 시간만 따로 측정).
 */
#define _CRT_SECURE_NO_WARNINGS
#if !defined(_WIN32) && !defined(__APPLE__)
#define _POSIX_C_SOURCE 200809L /* 엄격한 -std=c11에서도 clock_gettime/CLOCK_MONOTONIC 선언 */
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#if defined(_WIN32)
#include <windows.h>
#endif

#if defined(__GNUC__)
#define INL static inline __attribute__((always_inline))
#else
#define INL static inline
#endif

typedef unsigned long long u64;

typedef struct {
    int id;
    int total;
} Rec;

typedef struct {
    int max;   /* 구간의 최대 총점 */
    int start; /* 구간의 시작 위치 */
} Idx;

/* 비교 1회. c가 NULL이면 세지 않는다 (시간 측정용) */
INL int cmpk(int key, int v, u64* c) {
    if (c) ++*c;
    return (key > v) - (key < v);
}

/* ---------- 동일 총점 모두 찾기 (이진/보간 공통) ---------- */
INL int expand(const int* a, int n, int pos, int key, u64* cd, int* first) {
    int l = pos, r = pos;
    while (l > 0 && cmpk(key, a[l - 1], cd) == 0) l--;
    while (r < n - 1 && cmpk(key, a[r + 1], cd) == 0) r++;
    *first = l;
    return r - l + 1;
}

/* ---------- 이진 탐색: 일치 위치 또는 -1 ---------- */
INL int bin_pos(const int* a, int n, int key, u64* cs) {
    int lo = 0, hi = n - 1;
    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2, c = cmpk(key, a[mid], cs);
        if (c == 0) return mid;
        if (c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    return -1;
}

/* ---------- 보간 탐색: 일치 위치 또는 -1 ---------- */
INL int interp_pos(const int* a, int n, int key, u64* cs) {
    int lo = 0, hi = n - 1;
    int cl = cmpk(key, a[lo], cs), ch = cmpk(key, a[hi], cs);

    for (;;) {
        int p, c;
        if (cl < 0 || ch > 0) return -1; /* 범위 밖 */
        if (cl == 0) return lo;
        if (ch == 0) return hi;
        /* 여기서는 a[lo] < key < a[hi] */
        if (hi - lo <= 1) return -1;
        p = lo + (int)(((long long)(key - a[lo]) * (hi - lo)) / (a[hi] - a[lo]));
        if (p <= lo) p = lo + 1;
        if (p >= hi) p = hi - 1;
        c = cmpk(key, a[p], cs);
        if (c == 0) return p;
        if (c < 0) {
            hi = p;
            ch = c;
        }
        else {
            lo = p;
            cl = c;
        }
    }
}

/* ---------- 색인 검색 ---------- */
INL int idx_search(const Idx* ix, int m, const int* a, int n, int key, u64* ci, u64* cb, u64* cd, int* first) {
    int i, j, end, k;

    for (i = 0; i < m; i++)
        if (cmpk(key, ix[i].max, ci) <= 0) break;
    if (i == m) return 0;
    end = (i + 1 < m) ? ix[i + 1].start : n;
    for (j = ix[i].start; j < end; j++) {
        int c = cmpk(key, a[j], cb);
        if (c == 0) goto found;
        if (c < 0) return 0;
    }
    return 0;
found:
    *first = j;
    for (k = j + 1; k < n; k++)
        if (cmpk(key, a[k], cd) != 0) break;
    return k - j;
}

static void build_index(Idx* ix, int m, const int* a, int n) {
    int i;
    for (i = 0; i < m; i++) {
        int s = (int)((long long)i * n / m), e = (int)((long long)(i + 1) * n / m) - 1;
        ix[i].start = s;
        ix[i].max = a[e];
    }
}

/* ---------- 시간 측정용 래퍼 (비교 횟수를 세지 않음) ---------- */
static const int* g_a;
static int g_n;
static const Idx* g_ix;
static int g_m;
static volatile int g_sink;

static int fast_bin(int key) {
    int p = bin_pos(g_a, g_n, key, NULL), f;
    return p < 0 ? 0 : expand(g_a, g_n, p, key, NULL, &f);
}
static int fast_interp(int key) {
    int p = interp_pos(g_a, g_n, key, NULL), f;
    return p < 0 ? 0 : expand(g_a, g_n, p, key, NULL, &f);
}
static int fast_idx(int key) {
    int f;
    return idx_search(g_ix, g_m, g_a, g_n, key, NULL, NULL, NULL, &f);
}

/* 현재 시각(ns): Windows는 QueryPerformanceCounter, POSIX는 clock_gettime(CLOCK_MONOTONIC),
 * 둘 다 없으면 C11 표준 timespec_get으로 대체한다 */
static double now_ns(void) {
#if defined(_WIN32)
    LARGE_INTEGER f, c;
    QueryPerformanceFrequency(&f);
    QueryPerformanceCounter(&c);
    return (double)c.QuadPart * 1e9 / (double)f.QuadPart;
#elif defined(CLOCK_MONOTONIC) && !defined(FORCE_TIMESPEC_GET)
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
#else
    struct timespec t;
    timespec_get(&t, TIME_UTC);
    return (double)t.tv_sec * 1e9 + (double)t.tv_nsec;
#endif
}

/* 키 목록을 reps번 반복 검색하는 한 번의 배치 (경과 시간 ns를 el에 저장) */
#define BATCH(FN, keys, nk, reps, el)                                        \
    do {                                                                     \
        size_t r_, k_;                                                       \
        int acc_ = 0;                                                        \
        double t0_ = now_ns();                                               \
        for (r_ = 0; r_ < (reps); r_++)                                      \
            for (k_ = 0; k_ < (size_t)(nk); k_++) acc_ += FN((keys)[k_]);    \
        (el) = now_ns() - t0_;                                               \
        g_sink = acc_;                                                       \
    } while (0)

/* 검색 1회당 평균 시간(ns): 배치 하나가 15ms 이상 되도록 반복 횟수를 정한 뒤,
 * 같은 배치를 NTR번 측정해 각 배치의 1회당 평균 시간 중 중앙값을 사용한다 (잡음 완화) */
#define NTR 9
#define MEASURE(FN, keys, nk, out)                                           \
    do {                                                                     \
        size_t reps_ = 1;                                                    \
        double tr_[NTR], el_;                                                \
        int a_, b_;                                                          \
        for (;;) {                                                           \
            BATCH(FN, keys, nk, reps_, el_);                                 \
            if (el_ >= 15e6) break;                                          \
            reps_ *= 2;                                                      \
        }                                                                    \
        for (a_ = 0; a_ < NTR; a_++) {                                       \
            BATCH(FN, keys, nk, reps_, el_);                                 \
            tr_[a_] = el_ / ((double)reps_ * (double)(nk));                  \
        }                                                                    \
        for (a_ = 1; a_ < NTR; a_++) {                                       \
            double x_ = tr_[a_];                                             \
            for (b_ = a_; b_ > 0 && tr_[b_ - 1] > x_; b_--) tr_[b_] = tr_[b_ - 1]; \
            tr_[b_] = x_;                                                    \
        }                                                                    \
        (out) = tr_[NTR / 2];                                                \
    } while (0)

 /* ---------- 데이터 입력 ---------- */
static int cmp_rec(const void* x, const void* y) {
    const Rec* a = (const Rec*)x, * b = (const Rec*)y;
    if (a->total != b->total) return a->total < b->total ? -1 : 1;
    return a->id < b->id ? -1 : a->id > b->id;
}

static Rec* read_csv(const char* path, int* out_n) {
    FILE* f = fopen(path, "r");
    char line[512];
    Rec* arr = NULL;
    int n = 0, cap = 0;

    if (!f) return NULL;
    if (!fgets(line, sizeof line, f)) {
        fclose(f);
        return NULL;
    }
    while (fgets(line, sizeof line, f)) {
        int id, k, e, m;
        char name[64], gender[8];
        line[strcspn(line, "\r\n")] = '\0';
        if (sscanf(line, "%d,%63[^,],%7[^,],%d,%d,%d", &id, name, gender, &k, &e, &m) != 6) continue;
        if (n == cap) {
            cap = cap ? cap * 2 : 1024;
            arr = (Rec*)realloc(arr, (size_t)cap * sizeof * arr);
            if (!arr) {
                fclose(f);
                return NULL;
            }
        }
        arr[n].id = id;
        arr[n].total = k + e + m;
        n++;
    }
    fclose(f);
    *out_n = n;
    return arr;
}

/* 키 1개에 대한 세 방법의 결과가 기준(선형 탐색)과 같은지 */
static int ref_search(const int* a, int n, int key, int* first) {
    int i, c = 0;
    *first = -1;
    for (i = 0; i < n; i++)
        if (a[i] == key) {
            if (c == 0) *first = i;
            c++;
        }
    return c;
}

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "dataset_id_ascending.csv";
    static const int mlist[] = { 1, 2, 5, 10, 20, 50, 100, 150, 200, 300, 500, 1000, 2000, 5000, 10000 };
    const int nml = (int)(sizeof mlist / sizeof mlist[0]), MSCAN = 2000;
    int n = 0, i, v, maxv, bad = 0, ns = 0, nf = 0, nk, mi;
    Rec* rec;
    int* a, * keys;
    char present[1024];

    rec = read_csv(path, &n);
    if (!rec || n == 0) {
        fprintf(stderr, "cannot read %s\n", path);
        return 1;
    }
    qsort(rec, (size_t)n, sizeof * rec, cmp_rec); /* 총점 오름차순 */
    a = (int*)malloc((size_t)n * sizeof * a);
    for (i = 0; i < n; i++) a[i] = rec[i].total;
    g_a = a;
    g_n = n;

    /* 검색 키: 성공 = 존재하는 모든 서로 다른 총점, 실패 = [0, 300] 중 존재하지 않는 총점 */
    memset(present, 0, sizeof present);
    for (i = 0; i < n; i++) present[a[i]] = 1;
    maxv = 300;
    keys = (int*)malloc((size_t)(maxv + 1) * sizeof * keys);
    for (v = 0; v <= maxv; v++)
        if (present[v]) keys[ns++] = v;
    for (v = 0; v <= maxv; v++)
        if (!present[v]) keys[ns + nf++] = v;
    nk = ns + nf;

    printf("Students: %d, total range: %d ~ %d, distinct totals: %d\n", n, a[0], a[n - 1], ns);
    printf("Search keys: %d successful (every distinct total) + %d unsuccessful (absent totals in 0~%d)\n\n", ns,
        nf, maxv);

    /* ================= Experiment 1 ================= */
    {
        u64 bs[2] = { 0, 0 }, bd[2] = { 0, 0 }, is[2] = { 0, 0 }, id_[2] = { 0, 0 }; /* [0]=성공, [1]=실패 */
        double tb[2], ti[2];
        int g;

        for (i = 0; i < nk; i++) {
            int key = keys[i], f, rf, rc, p, cnt;
            rc = ref_search(a, n, key, &rf);
            g = i < ns ? 0 : 1;

            p = bin_pos(a, n, key, &bs[g]);
            cnt = p < 0 ? 0 : expand(a, n, p, key, &bd[g], &f);
            if (cnt != rc || (cnt && f != rf)) bad++;

            p = interp_pos(a, n, key, &is[g]);
            cnt = p < 0 ? 0 : expand(a, n, p, key, &id_[g], &f);
            if (cnt != rc || (cnt && f != rf)) bad++;
        }
        MEASURE(fast_bin, keys, ns, tb[0]);
        MEASURE(fast_bin, keys + ns, nf, tb[1]);
        MEASURE(fast_interp, keys, ns, ti[0]);
        MEASURE(fast_interp, keys + ns, nf, ti[1]);

        printf("[Experiment 1]  (averages over %d keys, each key searched repeatedly for timing)\n", nk);
        printf("Method                 Avg.Comparisons    Avg.Time(ns)\n");
        printf("------------------------------------------------------\n");
        printf("Binary Search          %-18.2f %.1f\n", (double)(bs[0] + bd[0] + bs[1] + bd[1]) / nk,
            (tb[0] * ns + tb[1] * nf) / nk);
        printf("Interpolation Search   %-18.2f %.1f\n\n", (double)(is[0] + id_[0] + is[1] + id_[1]) / nk,
            (ti[0] * ns + ti[1] * nf) / nk);

        printf("Detail (per search)       Search-phase cmp   Duplicate-check cmp   Time(ns)\n");
        printf("---------------------------------------------------------------------------\n");
        printf("Binary        success     %-18.2f %-21.2f %.1f\n", (double)bs[0] / ns, (double)bd[0] / ns, tb[0]);
        printf("Interpolation success     %-18.2f %-21.2f %.1f\n", (double)is[0] / ns, (double)id_[0] / ns, ti[0]);
        printf("Binary        failure     %-18.2f %-21.2f %.1f\n", (double)bs[1] / nf, (double)bd[1] / nf, tb[1]);
        printf("Interpolation failure     %-18.2f %-21.2f %.1f\n\n", (double)is[1] / nf, (double)id_[1] / nf, ti[1]);
    }

    /* ================= Experiment 2 ================= */
    {
        Idx* ix = (Idx*)malloc((size_t)(MSCAN > n ? MSCAN : n) * sizeof * ix);
        double* avgc = (double*)malloc((size_t)(MSCAN + 1) * sizeof * avgc);
        int bestc = 1, bestt = -1;
        double bestt_time = 1e300;
        u64 bestc_total = ~0ULL;

        /* 1) m = 1..MSCAN 전체에 대해 평균 비교 횟수 (결정적 값) */
        for (v = 1; v <= MSCAN && v <= n; v++) {
            u64 ci = 0, cb = 0, cd = 0;
            build_index(ix, v, a, n);
            for (i = 0; i < nk; i++) {
                int f = -1, rf, rc = ref_search(a, n, keys[i], &rf);
                int cnt = idx_search(ix, v, a, n, keys[i], &ci, &cb, &cd, &f);
                if (cnt != rc || (cnt && f != rf)) bad++;
            }
            avgc[v] = (double)(ci + cb + cd) / nk;
            if (ci + cb + cd < bestc_total) {
                bestc_total = ci + cb + cd;
                bestc = v;
            }
        }

        /* 2) 표에 쓸 m: 비교 횟수 + 실행시간 + 생성 시간 */
        printf("[Experiment 2]  (same %d keys for every m)\n", nk);
        printf("Index Size (m)    Avg.Comparisons    Avg.Time(ns)    Index cmp   Block cmp   Dup-check cmp   Build Time(us)\n");
        printf("--------------------------------------------------------------------------------------------------------\n");
        for (mi = 0; mi <= nml; mi++) {
            int m = mi < nml ? mlist[mi] : bestc;
            u64 ci = 0, cb = 0, cd = 0;
            double t, tbuild;
            size_t reps = 1;
            double tb_[NTR];
            int w;

            if (m > n) continue;
            if (mi == nml) {
                int dup = 0, q;
                for (q = 0; q < nml; q++) dup |= (mlist[q] == m);
                if (dup) continue;
            }
            build_index(ix, m, a, n);
            for (i = 0; i < nk; i++) {
                int f = -1;
                idx_search(ix, m, a, n, keys[i], &ci, &cb, &cd, &f);
            }
            g_ix = ix;
            g_m = m;
            MEASURE(fast_idx, keys, nk, t);
            /* 색인표 생성 시간 (검색 시간과 별도, 중앙값) */
            for (;;) {
                size_t r;
                double t0 = now_ns(), el;
                for (r = 0; r < reps; r++) {
                    build_index(ix, m, a, n);
                    g_sink = ix[m - 1].max;
                }
                el = now_ns() - t0;
                if (el >= 5e6) break;
                reps *= 2;
            }
            for (w = 0; w < NTR; w++) {
                size_t r;
                double t0 = now_ns();
                for (r = 0; r < reps; r++) {
                    build_index(ix, m, a, n);
                    g_sink = ix[m - 1].max;
                }
                tb_[w] = (now_ns() - t0) / (double)reps;
            }
            for (w = 1; w < NTR; w++) {
                double x = tb_[w];
                int z;
                for (z = w; z > 0 && tb_[z - 1] > x; z--) tb_[z] = tb_[z - 1];
                tb_[z] = x;
            }
            tbuild = tb_[NTR / 2];
            printf("%-17d %-18.2f %-15.1f %-11.2f %-11.2f %-15.2f %.2f%s\n", m, (double)(ci + cb + cd) / nk, t,
                (double)ci / nk, (double)cb / nk, (double)cd / nk, tbuild / 1000.0,
                mi == nml ? "   <- best by comparisons" : "");
            if (t < bestt_time) {
                bestt_time = t;
                bestt = m;
            }
        }
        printf("\nBest Index Size (fewest avg comparisons, scanned m = 1..%d): %d  (%.2f comparisons)\n", MSCAN,
            bestc, avgc[bestc]);
        printf("Best Index Size (shortest avg time among the m values above): %d  (%.1f ns)\n", bestt, bestt_time);
        free(avgc);
        free(ix);
    }

    printf("\nVerification against linear search (all keys, all methods): %s\n", bad ? "MISMATCH" : "OK");
    free(keys);
    free(a);
    free(rec);
    return bad != 0;
}