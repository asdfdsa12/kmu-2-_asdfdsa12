#define _CRT_SECURE_NO_WARNINGS
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <stdint.h>

#define DATA_FILE "dataset_id_ascending(100 sampled).csv"
#define STUDENT_COUNT 100
#define SEARCH_COUNT 1000000
#define NAME_LEN 64

typedef struct {
    long long id;
    char name[NAME_LEN];
    char gender;
    int korean, english, math;
} Student;

typedef struct {
    Student data;
    int used;
} Entry;

typedef struct {
    int m, s, capacity;
    Entry* slots;
    long long collisions;
    int max_probe;
} HashTable;

typedef int (*HashFunc)(long long, int);

static int division_hash(long long id, int m) {
    return (int)(id % m);
}

/* 학번 제곱값을 12자리로 보고 가운데 3자리를 추출한다. */
static int midsquare_hash(long long id, int m) {
    unsigned long long square = (unsigned long long)id * (unsigned long long)id;
    char digits[32];
    char padded[13];
    snprintf(digits, sizeof(digits), "%llu", square);
    int len = (int)strlen(digits);
    if (len > 12) {
        /* 12자리보다 길면 가운데 3자리를 직접 선택 */
        int start = (len - 3) / 2;
        char middle[4] = { digits[start], digits[start + 1], digits[start + 2], '\0' };
        return atoi(middle) % m;
    }
    memset(padded, '0', 12);
    padded[12] = '\0';
    memcpy(padded + (12 - len), digits, (size_t)len);
    return atoi(padded + 4) % m;
}

/* 오른쪽부터 2자리씩 분할해 합산한다. */
static int folding_hash(long long id, int m) {
    int sum = 0;
    while (id > 0) {
        sum += (int)(id % 100);
        id /= 100;
    }
    return sum % m;
}

static int load_students(const char* filename, Student students[], int max_count) {
    FILE* fp = fopen(filename, "r");
    char line[256];
    int count = 0;
    if (!fp) {
        perror("CSV 파일 열기 실패");
        return -1;
    }
    /* 첫 줄은 헤더 */
    if (!fgets(line, sizeof(line), fp)) {
        fclose(fp);
        return 0;
    }
    while (count < max_count && fgets(line, sizeof(line), fp)) {
        Student st;
        char gender;
        long long id;
        char name[NAME_LEN];
        int k, e, m;
        if (sscanf(line, "%lld,%63[^,],%c,%d,%d,%d", &id, name, &gender, &k, &e, &m) == 6) {
            st.id = id;
            strncpy(st.name, name, NAME_LEN - 1);
            st.name[NAME_LEN - 1] = '\0';
            st.gender = gender;
            st.korean = k;
            st.english = e;
            st.math = m;
            students[count++] = st;
        }
    }
    fclose(fp);
    return count;
}

static HashTable create_table(int m, int s) {
    HashTable ht;
    ht.m = m;
    ht.s = s;
    ht.capacity = m * s;
    ht.slots = (Entry*)calloc((size_t)ht.capacity, sizeof(Entry));
    ht.collisions = 0;
    ht.max_probe = 0;
    return ht;
}

static void free_table(HashTable* ht) {
    free(ht->slots);
    ht->slots = NULL;
}

/* 해시 결과 버킷의 첫 슬롯(bucket * s)부터 전체 슬롯을 선형 조사한다. */
static int hash_insert(HashTable* ht, Student st, HashFunc hash) {
    int bucket = hash(st.id, ht->m);
    int start = bucket * ht->s;
    int probes;
    for (probes = 0; probes < ht->capacity; ++probes) {
        int index = (start + probes) % ht->capacity;
        if (!ht->slots[index].used) {
            ht->slots[index].data = st;
            ht->slots[index].used = 1;
            if (probes > ht->max_probe) ht->max_probe = probes;
            return 1;
        }
        ht->collisions++;
    }
    return 0;
}

static Student* hash_search(HashTable* ht, long long id, HashFunc hash) {
    int bucket = hash(id, ht->m);
    int start = bucket * ht->s;
    for (int probes = 0; probes < ht->capacity; ++probes) {
        int index = (start + probes) % ht->capacity;
        if (!ht->slots[index].used) return NULL;
        if (ht->slots[index].data.id == id) return &ht->slots[index].data;
    }
    return NULL;
}

static int compare_id(const void* a, const void* b) {
    const Student* x = (const Student*)a;
    const Student* y = (const Student*)b;
    return (x->id > y->id) - (x->id < y->id);
}

static Student* binary_search_student(Student arr[], int n, long long id) {
    int low = 0, high = n - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (arr[mid].id == id) return &arr[mid];
        if (arr[mid].id < id) low = mid + 1;
        else high = mid - 1;
    }
    return NULL;
}

static void print_student(const Student* st) {
    if (!st) {
        printf("검색 결과가 없습니다.\n");
        return;
    }
    printf("학번: %lld\n이름: %s\n국어: %d\n영어: %d\n수학: %d\n총점: %d\n",
        st->id, st->name, st->korean, st->english, st->math,
        st->korean + st->english + st->math);
}

static void experiment1(Student students[], int n) {
    const int m_values[2] = { 101, 100 };
    const char* labels[2] = { "Prime", "Non-Prime" };
    printf("\n[Experiment 1] Prime vs Non-Prime\n");
    printf("Type        m     s     Capacity     Collisions\n");
    printf("------------------------------------------------\n");
    for (int t = 0; t < 2; ++t) {
        HashTable ht = create_table(m_values[t], 2);
        for (int i = 0; i < n; ++i) hash_insert(&ht, students[i], division_hash);
        printf("%-10s  %-5d %-5d %-12d %lld\n", labels[t], ht.m, ht.s, ht.capacity, ht.collisions);
        free_table(&ht);
    }
}

static void experiment2(Student students[], int n) {
    const char* names[] = { "Division", "Mid-Square", "Folding" };
    HashFunc funcs[] = { division_hash, midsquare_hash, folding_hash };
    const int m = 101, s = 2;
    printf("\n[Experiment 2] Hash Functions (m=%d, s=%d)\n", m, s);
    printf("Method         Collisions    Max Probe Length\n");
    printf("------------------------------------------------\n");
    for (int f = 0; f < 3; ++f) {
        int distribution[101] = { 0 };
        HashTable ht = create_table(m, s);
        for (int i = 0; i < n; ++i) {
            int b = funcs[f](students[i].id, m);
            distribution[b]++;
            hash_insert(&ht, students[i], funcs[f]);
        }
        printf("%-14s %-13lld %d\n", names[f], ht.collisions, ht.max_probe);
        printf("  Bucket distribution (bucket: key count)\n  ");
        int printed = 0;
        for (int b = 0; b < m; ++b) {
            if (distribution[b] > 0) {
                printf("%d:%d  ", b, distribution[b]);
                if (++printed % 8 == 0) printf("\n  ");
            }
        }
        printf("\n");
        free_table(&ht);
    }
}

static void experiment3(Student students[], int n) {
    const int m = 101, s = 2;
    HashTable ht = create_table(m, s);
    Student sorted[STUDENT_COUNT];
    volatile long long checksum = 0;
    const int searches = SEARCH_COUNT;
    for (int i = 0; i < n; ++i) hash_insert(&ht, students[i], division_hash);
    memcpy(sorted, students, (size_t)n * sizeof(Student));
    qsort(sorted, (size_t)n, sizeof(Student), compare_id);

    srand(42);
    long long target = students[rand() % n].id;
    printf("\n[Experiment 3] Search Performance\n");
    printf("Selected ID: %lld\n", target);
    printf("Searches : %d\n", searches);

    clock_t begin = clock();
    for (int i = 0; i < searches; ++i) {
        Student* found = hash_search(&ht, target, division_hash);
        if (found) checksum += found->id;
    }
    clock_t end = clock();
    double hash_total = (double)(end - begin) / CLOCKS_PER_SEC;

    begin = clock();
    for (int i = 0; i < searches; ++i) {
        Student* found = binary_search_student(sorted, n, target);
        if (found) checksum += found->id;
    }
    end = clock();
    double binary_total = (double)(end - begin) / CLOCKS_PER_SEC;

    printf("Method           Total Time (sec)    Average Time (us)\n");
    printf("------------------------------------------------------\n");
    printf("Hash Search      %-19.6f %.6f\n", hash_total, hash_total * 1000000.0 / searches);
    printf("Binary Search    %-19.6f %.6f\n", binary_total, binary_total * 1000000.0 / searches);
    printf("(checksum: %lld)\n", checksum);

    printf("\n[Student Search Result]\n");
    print_student(hash_search(&ht, target, division_hash));
    free_table(&ht);
}

int main(int argc, char* argv[]) {
    const char* filename = (argc >= 2) ? argv[1] : DATA_FILE;
    Student students[STUDENT_COUNT];
    int n = load_students(filename, students, STUDENT_COUNT);
    if (n < 0) return 1;
    if (n == 0) {
        fprintf(stderr, "학생 데이터를 읽지 못했습니다.\n");
        return 1;
    }
    printf("CSV file: %s\nLoaded students: %d\n", filename, n);
    experiment1(students, n);
    experiment2(students, n);
    experiment3(students, n);
    return 0;
}
