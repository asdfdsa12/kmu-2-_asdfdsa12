/*
 * 학생 이름 검색: 순차 탐색 vs 퀵 정렬 + 이진 탐색의 총 비교 횟수를 검색 횟수 K별로 비교
 *
 * 빌드: gcc -O2 -Wall -Wextra -o student_search student_search.c
 * 실행: ./student_search [CSV 경로] [검색할 이름 ...]
 *        (이름을 주지 않으면 예시 이름 3개로 검색 결과를 출력한다)
 *
 * 비교 횟수: 이름 문자열 비교(cmp_name) 호출 1회 = 1회. CSV 읽기·총점 계산·출력은 세지 않는다.
 * 순차 탐색   : 동명이인을 모두 찾아야 하므로 매 검색마다 배열 전체를 비교한다.
 * 퀵 + 이진   : 복사본을 이름 기준 퀵 정렬(3점 중앙값 피벗, Hoare 분할)한 뒤 이진 탐색으로
 *                일치 항목 하나를 찾고, 좌우 이웃을 비교해 동명이인을 모두 확인한다.
 */
#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define NAME_LEN 64
#define LINE_LEN 512

typedef struct {
    int id;
    char name[NAME_LEN];
    char gender;
    int korean, english, math, total;
    int orig; /* 원본 배열에서의 위치 (결과 비교용) */
} Student;

static unsigned long long g_cmp; /* 이름 비교 횟수 */

static int cmp_name(const char* a, const char* b) {
    g_cmp++;
    return strcmp(a, b);
}

/* ---------- 데이터 입력 ---------- */
static Student* read_csv(const char* path, int* out_n) {
    FILE* f = fopen(path, "r");
    char line[LINE_LEN];
    Student* arr = NULL;
    int n = 0, cap = 0;

    if (!f) return NULL;
    if (!fgets(line, sizeof line, f)) { /* 헤더 */
        fclose(f);
        return NULL;
    }
    while (fgets(line, sizeof line, f)) {
        Student s;
        char gender[8];
        line[strcspn(line, "\r\n")] = '\0';
        if (line[0] == '\0') continue;
        if (sscanf(line, "%d,%63[^,],%7[^,],%d,%d,%d", &s.id, s.name, gender, &s.korean, &s.english,
            &s.math) != 6)
            continue;
        s.gender = gender[0];
        s.total = s.korean + s.english + s.math;
        s.orig = n;
        if (n == cap) {
            cap = cap ? cap * 2 : 1024;
            arr = (Student*)realloc(arr, (size_t)cap * sizeof * arr);
            if (!arr) {
                fclose(f);
                return NULL;
            }
        }
        arr[n++] = s;
    }
    fclose(f);
    *out_n = n;
    return arr;
}

/* ---------- 퀵 정렬 (이름 기준 오름차순) ---------- */
static void swap_st(Student* a, Student* b) {
    Student t = *a;
    *a = *b;
    *b = t;
}

static void quick_sort(Student* a, int lo, int hi) {
    while (lo < hi) {
        int mid = lo + (hi - lo) / 2, i, j;
        char pv[NAME_LEN];

        /* 3점 중앙값: a[lo] <= a[mid] <= a[hi] 가 되도록 정렬 */
        if (cmp_name(a[mid].name, a[lo].name) < 0) swap_st(&a[mid], &a[lo]);
        if (cmp_name(a[hi].name, a[lo].name) < 0) swap_st(&a[hi], &a[lo]);
        if (cmp_name(a[hi].name, a[mid].name) < 0) swap_st(&a[hi], &a[mid]);
        strcpy(pv, a[mid].name);

        i = lo;
        j = hi;
        while (i <= j) {
            while (cmp_name(a[i].name, pv) < 0) i++;
            while (cmp_name(pv, a[j].name) < 0) j--;
            if (i <= j) {
                swap_st(&a[i], &a[j]);
                i++;
                j--;
            }
        }
        /* 작은 쪽을 재귀, 큰 쪽은 반복 -> 재귀 깊이 O(log n) */
        if (j - lo < hi - i) {
            quick_sort(a, lo, j);
            lo = i;
        }
        else {
            quick_sort(a, i, hi);
            hi = j;
        }
    }
}

/* ---------- 탐색 ---------- */
/* 순차 탐색: 일치한 원본 위치를 out에 담고 개수를 반환 */
static int sequential_search(const Student* a, int n, const char* name, int* out) {
    int i, m = 0;
    for (i = 0; i < n; i++)
        if (cmp_name(name, a[i].name) == 0) out[m++] = a[i].orig;
    return m;
}

/* 이진 탐색 + 동명이인 확인 */
static int binary_search_all(const Student* s, int n, const char* name, int* out) {
    int lo = 0, hi = n - 1, pos = -1, l, r, m = 0, i, j;

    while (lo <= hi) {
        int mid = lo + (hi - lo) / 2, c = cmp_name(name, s[mid].name);
        if (c == 0) {
            pos = mid;
            break;
        }
        if (c < 0) hi = mid - 1;
        else lo = mid + 1;
    }
    if (pos < 0) return 0;
    l = pos;
    while (l > 0 && cmp_name(name, s[l - 1].name) == 0) l--;
    r = pos;
    while (r < n - 1 && cmp_name(name, s[r + 1].name) == 0) r++;
    for (i = l; i <= r; i++) out[m++] = s[i].orig;
    /* 퀵 정렬은 불안정하므로 원본 순서(학번 순)로 맞춘다 (비교 횟수에 포함하지 않음) */
    for (i = 1; i < m; i++) {
        int x = out[i];
        for (j = i; j > 0 && out[j - 1] > x; j--) out[j] = out[j - 1];
        out[j] = x;
    }
    return m;
}

/* ---------- 출력 ---------- */
static void print_result(const Student* orig, const int* idx, int m, const char* name) {
    int i;
    printf("Search Result\n");
    if (m == 0) {
        printf("Name    : %s\nNot found\n\n", name);
        return;
    }
    for (i = 0; i < m; i++) {
        const Student* s = &orig[idx[i]];
        printf("ID      : %d\nName    : %s\nKorean  : %d\nEnglish : %d\nMath    : %d\nTotal   : %d\n", s->id,
            s->name, s->korean, s->english, s->math, s->total);
        if (i + 1 < m) printf("\n");
    }
    printf("(%d match%s)\n\n", m, m == 1 ? "" : "es");
}

/* ---------- 검색 이름 목록 (고정 시드, 존재 70% / 부재 30%) ---------- */
static unsigned long long g_seed = 20240601ULL;
static unsigned rnd(void) {
    g_seed = g_seed * 6364136223846793005ULL + 1442695040888963407ULL;
    return (unsigned)(g_seed >> 33);
}

int main(int argc, char** argv) {
    const char* path = argc > 1 ? argv[1] : "dataset_id_ascending.csv";
    static const int kvals[] = { 1, 2, 5, 10, 15, 20, 25, 30, 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    const int nk = (int)(sizeof kvals / sizeof kvals[0]), kmax = kvals[nk - 1];
    static const char* demo[] = { "Liam", "Ryan", "Nobody" };
    int n = 0, i, k, ki, cross = -1, mismatches = 0;
    Student* orig, * sorted;
    int* m1, * m2;
    unsigned long long qs_cmp, seq_total = 0, bin_total, * seq_cum, * bin_cum;
    char (*names)[NAME_LEN];

    orig = read_csv(path, &n);
    if (!orig || n == 0) {
        fprintf(stderr, "cannot read %s\n", path);
        return 1;
    }

    /* 원본 복사본을 퀵 정렬 (비교 횟수 측정) */
    sorted = (Student*)malloc((size_t)n * sizeof * sorted);
    m1 = (int*)malloc((size_t)n * sizeof * m1);
    m2 = (int*)malloc((size_t)n * sizeof * m2);
    seq_cum = (unsigned long long*)malloc((size_t)(kmax + 1) * sizeof * seq_cum);
    bin_cum = (unsigned long long*)malloc((size_t)(kmax + 1) * sizeof * bin_cum);
    names = (char (*)[NAME_LEN])malloc((size_t)kmax * NAME_LEN);
    if (!sorted || !m1 || !m2 || !seq_cum || !bin_cum || !names) return 1;
    memcpy(sorted, orig, (size_t)n * sizeof * sorted);
    g_cmp = 0;
    quick_sort(sorted, 0, n - 1);
    qs_cmp = g_cmp;

    printf("Students loaded: %d\n\n", n);

    /* 검색 결과 출력 (두 방법의 결과가 같음을 확인) */
    for (i = 0; i < (argc > 2 ? argc - 2 : 3); i++) {
        const char* nm = argc > 2 ? argv[2 + i] : demo[i];
        int a = sequential_search(orig, n, nm, m1), b = binary_search_all(sorted, n, nm, m2);
        if (a != b || memcmp(m1, m2, (size_t)a * sizeof * m1) != 0) mismatches++;
        print_result(orig, m1, a, nm);
    }

    /* 검색 이름 kmax개 생성: 앞 K개가 K번째 실험의 목록이 되므로 K 증가 시 기존 목록에 추가됨 */
    for (i = 0; i < kmax; i++) {
        if (rnd() % 10 < 7) strcpy(names[i], orig[rnd() % (unsigned)n].name);
        else sprintf(names[i], "Absent_%d", i);
    }

    /* 검색을 실제로 수행하며 누적 비교 횟수 기록 */
    seq_cum[0] = bin_cum[0] = 0;
    for (k = 1; k <= kmax; k++) {
        unsigned long long c0;
        int a, b;

        c0 = g_cmp;
        a = sequential_search(orig, n, names[k - 1], m1);
        seq_total = g_cmp - c0;
        seq_cum[k] = seq_cum[k - 1] + seq_total;

        c0 = g_cmp;
        b = binary_search_all(sorted, n, names[k - 1], m2);
        bin_cum[k] = bin_cum[k - 1] + (g_cmp - c0);

        if (a != b || memcmp(m1, m2, (size_t)a * sizeof * m1) != 0) mismatches++;
        bin_total = qs_cmp + bin_cum[k];
        if (cross < 0 && bin_total < seq_cum[k]) cross = k;
    }

    printf("Comparison Results\n\n");
    printf("%-7s%-15s%s\n", "K", "Sequential", "Quick + Binary");
    printf("--------------------------------------\n");
    for (ki = 0; ki < nk; ki++) {
        k = kvals[ki];
        printf("%-7d%-15llu%llu\n", k, seq_cum[k], qs_cmp + bin_cum[k]);
    }
    printf("\nQuick sort comparisons (included once per K): %llu\n", qs_cmp);
    if (cross > 0) printf("Quick + Binary becomes cheaper than Sequential from K = %d\n", cross);
    printf("Result mismatches between methods: %d\n", mismatches);

    free(names);
    free(bin_cum);
    free(seq_cum);
    free(m2);
    free(m1);
    free(sorted);
    free(orig);
    return 0;
}
