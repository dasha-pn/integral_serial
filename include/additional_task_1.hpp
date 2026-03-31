
#ifndef TEMPLATE_ADDITIONAL_TASK_1_H
#define TEMPLATE_ADDITIONAL_TASK_1_H

#include "config_parser.hpp"

enum ExitCode {
    OK = 0,
    WRONG_ARGUMENT_COUNT = 1,
    WRONG_FUNCTION_INDEX = 2,
    CONFIG_FILE_OPEN_ERROR = 3,
    CONFIG_FILE_READ_ERROR = 5,
    PRECISION_NOT_REACHED = 16,
    OTHER_ERROR = 64
};

double monte_carlo(
    double (*func)(double, double),
    const Config& config,
    unsigned long long samples_number,
    double& absolute_error,
    double& relative_error
    );

#endif //TEMPLATE_ADDITIONAL_TASK_1_H