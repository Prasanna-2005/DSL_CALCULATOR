#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include "stats.h"

/* Global dataset storage */
typedef struct DatasetEntry {
    char *name;
    Dataset *dataset;
    struct DatasetEntry *next;
} DatasetEntry;

static DatasetEntry *datasets_head = NULL;

/* Helper function for sorting (used in median, quartiles) */
static int compare_doubles(const void *a, const void *b) {
    double diff = (*(double*)a - *(double*)b);
    return (diff > 0) - (diff < 0);
}

/* Dataset management functions */
Dataset* create_dataset(void) {
    Dataset *ds = (Dataset*)malloc(sizeof(Dataset));
    if (!ds) {
        fprintf(stderr, "Error: Memory allocation failed for dataset\n");
        return NULL;
    }
    
    ds->capacity = 100;
    ds->size = 0;
    ds->data = (double*)malloc(ds->capacity * sizeof(double));
    
    if (!ds->data) {
        fprintf(stderr, "Error: Memory allocation failed for dataset data\n");
        free(ds);
        return NULL;
    }
    
    return ds;
}

void add_data_point(Dataset *ds, double value) {
    if (!ds) return;
    
    if (ds->size >= ds->capacity) {
        /* Expand capacity */
        int new_capacity = ds->capacity * 2;
        if (new_capacity > MAX_DATA_POINTS) {
            new_capacity = MAX_DATA_POINTS;
        }
        
        if (ds->size >= new_capacity) {
            fprintf(stderr, "Error: Dataset is full (max %d points)\n", MAX_DATA_POINTS);
            return;
        }
        
        double *new_data = (double*)realloc(ds->data, new_capacity * sizeof(double));
        if (!new_data) {
            fprintf(stderr, "Error: Memory reallocation failed\n");
            return;
        }
        
        ds->data = new_data;
        ds->capacity = new_capacity;
    }
    
    ds->data[ds->size++] = value;
}

void free_dataset(Dataset *ds) {
    if (!ds) return;
    if (ds->data) free(ds->data);
    free(ds);
}

void clear_dataset(Dataset *ds) {
    if (!ds) return;
    ds->size = 0;
}

int get_dataset_size(Dataset *ds) {
    return ds ? ds->size : 0;
}

void print_dataset(Dataset *ds) {
    if (!ds || ds->size == 0) {
        printf("Dataset is empty\n");
        return;
    }
    
    printf("Dataset [%d points]: ", ds->size);
    for (int i = 0; i < ds->size && i < 20; i++) {
        printf("%.2f", ds->data[i]);
        if (i < ds->size - 1 && i < 19) printf(", ");
    }
    if (ds->size > 20) {
        printf(", ... (%d more)", ds->size - 20);
    }
    printf("\n");
}

/* Descriptive statistics functions */
double calculate_mean(Dataset *ds) {
    if (!ds || ds->size == 0) {
        fprintf(stderr, "Error: Cannot calculate mean of empty dataset\n");
        return 0;
    }
    
    double sum = 0;
    for (int i = 0; i < ds->size; i++) {
        sum += ds->data[i];
    }
    
    return sum / ds->size;
}

double calculate_median(Dataset *ds) {
    if (!ds || ds->size == 0) {
        fprintf(stderr, "Error: Cannot calculate median of empty dataset\n");
        return 0;
    }
    
    /* Create a sorted copy */
    double *sorted = (double*)malloc(ds->size * sizeof(double));
    if (!sorted) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        return 0;
    }
    
    memcpy(sorted, ds->data, ds->size * sizeof(double));
    qsort(sorted, ds->size, sizeof(double), compare_doubles);
    
    double median;
    if (ds->size % 2 == 0) {
        median = (sorted[ds->size/2 - 1] + sorted[ds->size/2]) / 2.0;
    } else {
        median = sorted[ds->size/2];
    }
    
    free(sorted);
    return median;
}

double calculate_mode(Dataset *ds) {
    if (!ds || ds->size == 0) {
        fprintf(stderr, "Error: Cannot calculate mode of empty dataset\n");
        return 0;
    }
    
    /* Simple mode calculation - finds most frequent value */
    /* For continuous data, this might not be very meaningful */
    double *sorted = (double*)malloc(ds->size * sizeof(double));
    if (!sorted) return ds->data[0];
    
    memcpy(sorted, ds->data, ds->size * sizeof(double));
    qsort(sorted, ds->size, sizeof(double), compare_doubles);
    
    double mode = sorted[0];
    int max_count = 1;
    int current_count = 1;
    
    for (int i = 1; i < ds->size; i++) {
        if (fabs(sorted[i] - sorted[i-1]) < 1e-9) {
            current_count++;
            if (current_count > max_count) {
                max_count = current_count;
                mode = sorted[i];
            }
        } else {
            current_count = 1;
        }
    }
    
    free(sorted);
    return mode;
}

double calculate_variance(Dataset *ds) {
    if (!ds || ds->size < 2) {
        fprintf(stderr, "Error: Need at least 2 data points for variance\n");
        return 0;
    }
    
    double mean = calculate_mean(ds);
    double sum_squared_diff = 0;
    
    for (int i = 0; i < ds->size; i++) {
        double diff = ds->data[i] - mean;
        sum_squared_diff += diff * diff;
    }
    
    /* Sample variance (n-1) */
    return sum_squared_diff / (ds->size - 1);
}

double calculate_stddev(Dataset *ds) {
    return sqrt(calculate_variance(ds));
}

double calculate_min(Dataset *ds) {
    if (!ds || ds->size == 0) {
        fprintf(stderr, "Error: Cannot find min of empty dataset\n");
        return 0;
    }
    
    double min = ds->data[0];
    for (int i = 1; i < ds->size; i++) {
        if (ds->data[i] < min) {
            min = ds->data[i];
        }
    }
    
    return min;
}

double calculate_max(Dataset *ds) {
    if (!ds || ds->size == 0) {
        fprintf(stderr, "Error: Cannot find max of empty dataset\n");
        return 0;
    }
    
    double max = ds->data[0];
    for (int i = 1; i < ds->size; i++) {
        if (ds->data[i] > max) {
            max = ds->data[i];
        }
    }
    
    return max;
}

double calculate_range(Dataset *ds) {
    return calculate_max(ds) - calculate_min(ds);
}

double calculate_sum(Dataset *ds) {
    if (!ds || ds->size == 0) return 0;
    
    double sum = 0;
    for (int i = 0; i < ds->size; i++) {
        sum += ds->data[i];
    }
    
    return sum;
}

/* Advanced statistics functions */
double calculate_quartile(Dataset *ds, int q) {
    if (!ds || ds->size == 0) {
        fprintf(stderr, "Error: Cannot calculate quartile of empty dataset\n");
        return 0;
    }
    
    if (q < 1 || q > 3) {
        fprintf(stderr, "Error: Quartile must be 1, 2, or 3\n");
        return 0;
    }
    
    /* Create a sorted copy */
    double *sorted = (double*)malloc(ds->size * sizeof(double));
    if (!sorted) return 0;
    
    memcpy(sorted, ds->data, ds->size * sizeof(double));
    qsort(sorted, ds->size, sizeof(double), compare_doubles);
    
    double position = q * (ds->size + 1) / 4.0;
    int lower = (int)floor(position) - 1;
    int upper = (int)ceil(position) - 1;
    
    if (lower < 0) lower = 0;
    if (upper >= ds->size) upper = ds->size - 1;
    
    double quartile;
    if (lower == upper) {
        quartile = sorted[lower];
    } else {
        double fraction = position - floor(position);
        quartile = sorted[lower] + fraction * (sorted[upper] - sorted[lower]);
    }
    
    free(sorted);
    return quartile;
}

double calculate_iqr(Dataset *ds) {
    return calculate_quartile(ds, 3) - calculate_quartile(ds, 1);
}

double calculate_skewness(Dataset *ds) {
    if (!ds || ds->size < 3) {
        fprintf(stderr, "Error: Need at least 3 data points for skewness\n");
        return 0;
    }
    
    double mean = calculate_mean(ds);
    double stddev = calculate_stddev(ds);
    
    if (stddev == 0) return 0;
    
    double sum_cubed = 0;
    for (int i = 0; i < ds->size; i++) {
        double z = (ds->data[i] - mean) / stddev;
        sum_cubed += z * z * z;
    }
    
    return sum_cubed / ds->size;
}

double calculate_kurtosis(Dataset *ds) {
    if (!ds || ds->size < 4) {
        fprintf(stderr, "Error: Need at least 4 data points for kurtosis\n");
        return 0;
    }
    
    double mean = calculate_mean(ds);
    double stddev = calculate_stddev(ds);
    
    if (stddev == 0) return 0;
    
    double sum_fourth = 0;
    for (int i = 0; i < ds->size; i++) {
        double z = (ds->data[i] - mean) / stddev;
        sum_fourth += z * z * z * z;
    }
    
    /* Excess kurtosis (subtract 3 for normal distribution) */
    return (sum_fourth / ds->size) - 3.0;
}

double calculate_coefficient_of_variation(Dataset *ds) {
    double mean = calculate_mean(ds);
    if (mean == 0) {
        fprintf(stderr, "Error: Cannot calculate CV when mean is zero\n");
        return 0;
    }
    
    double stddev = calculate_stddev(ds);
    return (stddev / fabs(mean)) * 100.0;  /* Return as percentage */
}

/* Correlation and regression */
double calculate_correlation(Dataset *ds1, Dataset *ds2) {
    if (!ds1 || !ds2 || ds1->size != ds2->size || ds1->size < 2) {
        fprintf(stderr, "Error: Datasets must have same size (>=2) for correlation\n");
        return 0;
    }
    
    double mean1 = calculate_mean(ds1);
    double mean2 = calculate_mean(ds2);
    
    double sum_product = 0;
    double sum_sq1 = 0;
    double sum_sq2 = 0;
    
    for (int i = 0; i < ds1->size; i++) {
        double diff1 = ds1->data[i] - mean1;
        double diff2 = ds2->data[i] - mean2;
        
        sum_product += diff1 * diff2;
        sum_sq1 += diff1 * diff1;
        sum_sq2 += diff2 * diff2;
    }
    
    double denominator = sqrt(sum_sq1 * sum_sq2);
    if (denominator == 0) return 0;
    
    return sum_product / denominator;
}

void calculate_linear_regression(Dataset *x, Dataset *y, double *slope, double *intercept) {
    if (!x || !y || !slope || !intercept || x->size != y->size || x->size < 2) {
        fprintf(stderr, "Error: Invalid datasets for linear regression\n");
        if (slope) *slope = 0;
        if (intercept) *intercept = 0;
        return;
    }
    
    double mean_x = calculate_mean(x);
    double mean_y = calculate_mean(y);
    
    double sum_xy = 0;
    double sum_xx = 0;
    
    for (int i = 0; i < x->size; i++) {
        double dx = x->data[i] - mean_x;
        double dy = y->data[i] - mean_y;
        
        sum_xy += dx * dy;
        sum_xx += dx * dx;
    }
    
    if (sum_xx == 0) {
        *slope = 0;
        *intercept = mean_y;
        return;
    }
    
    *slope = sum_xy / sum_xx;
    *intercept = mean_y - (*slope) * mean_x;
}

/* Probability functions */
double calculate_factorial(int n) {
    if (n < 0) {
        fprintf(stderr, "Error: Factorial undefined for negative numbers\n");
        return 0;
    }
    
    if (n > 170) {
        fprintf(stderr, "Error: Factorial too large (overflow)\n");
        return INFINITY;
    }
    
    double result = 1;
    for (int i = 2; i <= n; i++) {
        result *= i;
    }
    
    return result;
}

double calculate_permutation(int n, int r) {
    if (n < 0 || r < 0 || r > n) {
        fprintf(stderr, "Error: Invalid permutation parameters\n");
        return 0;
    }
    
    /* P(n,r) = n! / (n-r)! */
    double result = 1;
    for (int i = n; i > n - r; i--) {
        result *= i;
    }
    
    return result;
}

double calculate_combination(int n, int r) {
    if (n < 0 || r < 0 || r > n) {
        fprintf(stderr, "Error: Invalid combination parameters\n");
        return 0;
    }
    
    /* C(n,r) = n! / (r! * (n-r)!) */
    /* Optimize by using smaller factorial */
    if (r > n - r) {
        r = n - r;
    }
    
    double result = 1;
    for (int i = 0; i < r; i++) {
        result *= (n - i);
        result /= (i + 1);
    }
    
    return result;
}

/* Global dataset management */
void init_stats_runtime(void) {
    /* Initialize any global state if needed */
    datasets_head = NULL;
}

void set_current_dataset(const char *name, Dataset *ds) {
    if (!name || !ds) return;
    
    /* Check if dataset already exists */
    DatasetEntry *entry = datasets_head;
    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            /* Replace existing dataset */
            free_dataset(entry->dataset);
            entry->dataset = ds;
            return;
        }
        entry = entry->next;
    }
    
    /* Create new entry */
    entry = (DatasetEntry*)malloc(sizeof(DatasetEntry));
    if (!entry) return;
    
    entry->name = strdup(name);
    entry->dataset = ds;
    entry->next = datasets_head;
    datasets_head = entry;
}

Dataset* get_current_dataset(const char *name) {
    if (!name) return NULL;
    
    DatasetEntry *entry = datasets_head;
    while (entry) {
        if (strcmp(entry->name, name) == 0) {
            return entry->dataset;
        }
        entry = entry->next;
    }
    
    return NULL;
}

void list_datasets(void) {
    if (!datasets_head) {
        printf("No datasets defined.\n");
        return;
    }
    
    printf("Available datasets:\n");
    DatasetEntry *entry = datasets_head;
    while (entry) {
        printf("  %s: %d points\n", entry->name, entry->dataset->size);
        entry = entry->next;
    }
}

void clear_all_datasets(void) {
    DatasetEntry *entry = datasets_head;
    while (entry) {
        DatasetEntry *next = entry->next;
        free(entry->name);
        free_dataset(entry->dataset);
        free(entry);
        entry = next;
    }
    datasets_head = NULL;
}
