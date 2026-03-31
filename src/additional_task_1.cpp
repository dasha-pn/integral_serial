#include <random>
#include "functions.hpp"
#include "config_parser.hpp"
#include "additional_task_1.hpp"

struct statistics {
    unsigned long long num_of_points = 0;
    double mean = 0.0;
    double deviation_squared = 0.0;
};

//Welford
static void add(statistics &statistics, double value) {
    statistics.num_of_points++;
    double delta = value - statistics.mean;
    statistics.mean += delta / statistics.num_of_points;
    double delta_next = value - statistics.mean;
    statistics.deviation_squared += delta * delta_next;
}

static double variance(statistics &statistics) {
    if (statistics.num_of_points < 2) {
        return 0.0;
    }
    return statistics.deviation_squared / (statistics.num_of_points - 1);
}

double monte_carlo(
    double (*func)(double, double),
    const Config& config,
    unsigned long long samples_number,
    double& absolute_error,
    double& relative_error
    ) {

    std::random_device random_device;
    std::mt19937_64 generator(random_device());

    std::uniform_real_distribution<double> distribution_x(config.x_start, config.x_end);
    std::uniform_real_distribution<double> distribution_y(config.y_start, config.y_end);

    statistics statistics;

    const double area = (config.x_end - config.x_start) * (config.y_end - config.y_start);

    for (unsigned long long i = 0; i < samples_number; i++) {
        const double x = distribution_x(generator);
        const double y = distribution_y(generator);
        const double func_value = func(x, y);

        add(statistics, func_value);
    }

    double res = area * statistics.mean;

    double var = variance(statistics);                 // s^2
    double se_mean = std::sqrt(var / statistics.num_of_points);
    absolute_error = area * se_mean;

    if (std::abs(res) > 1e-12) relative_error = absolute_error / std::abs(res);
    else relative_error = 0.0;
    return res;
}
