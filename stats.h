#ifndef STATS_H
#define STATS_H

/**
 * Statistics Module for Mathematical DSL Calculator
 * Provides comprehensive statistical analysis functions
 */

/* Maximum number of data points in a dataset */
#define MAX_DATA_POINTS 1000

/* Dataset structure */
typedef struct {
    double *data;
    int size;
    int capacity;
} Dataset;

/* Dataset management functions */
Dataset* create_dataset(void);
void add_data_point(Dataset *ds, double value);
void free_dataset(Dataset *ds);
void clear_dataset(Dataset *ds);
int get_dataset_size(Dataset *ds);
void print_dataset(Dataset *ds);

/* Descriptive statistics functions */
double calculate_mean(Dataset *ds);
double calculate_median(Dataset *ds);
double calculate_mode(Dataset *ds);
double calculate_variance(Dataset *ds);
double calculate_stddev(Dataset *ds);
double calculate_min(Dataset *ds);
double calculate_max(Dataset *ds);
double calculate_range(Dataset *ds);
double calculate_sum(Dataset *ds);

/* Advanced statistics functions */
double calculate_quartile(Dataset *ds, int q);  /* q = 1, 2, or 3 */
double calculate_iqr(Dataset *ds);              /* Interquartile range */
double calculate_skewness(Dataset *ds);
double calculate_kurtosis(Dataset *ds);
double calculate_coefficient_of_variation(Dataset *ds);

/* Correlation and regression */
double calculate_correlation(Dataset *ds1, Dataset *ds2);
void calculate_linear_regression(Dataset *x, Dataset *y, double *slope, double *intercept);

/* Probability functions */
double calculate_permutation(int n, int r);
double calculate_combination(int n, int r);
double calculate_factorial(int n);

/* Global dataset management */
void init_stats_runtime(void);
void set_current_dataset(const char *name, Dataset *ds);
Dataset* get_current_dataset(const char *name);
void list_datasets(void);
void clear_all_datasets(void);

#endif /* STATS_H */
