#include <iostream>
#include <string>
#include <functional>
#include <cmath>
#include <iomanip>

#include <gsl/gsl_errno.h>

#include "functions.hpp"
#include "config_parser.hpp"
#include "time_measurements.hpp"

int integrate2D_gsl(
    const std::function<double(double,double)>& f2d,
    double x0, double x1,
    double y0, double y1,
    double abs_err, double rel_err,
    int max_subintervals,
    int qag_key,
    double* out_res,
    double* out_err
);

enum IS_error_codes_t {
    IS_err_OK = 0,
    IS_err_WrongArgs = 1,
    IS_err_WrongFuncIdx = 2,
    IS_err_FailedOpenConfig = 3,
    IS_err_FailedReadingConfig = 5,
    IS_err_TooManyIters = 16,
};

static double safe_rel_err(double abs_err, double res) {
    if (std::abs(res) > 1e-14) return std::abs(abs_err / res);
    return 0.0;
}

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Wrong number of arguments\n";
        return IS_err_WrongArgs;
    }

    int func_index = -1;
    try {
        func_index = std::stoi(argv[1]);
    } catch (...) {
        std::cerr << "Wrong function index\n";
        return IS_err_WrongFuncIdx;
    }

    const std::string config_file = argv[2];

    std::function<double(double,double)> target_func;
    switch (func_index) {
        case 1: target_func = function1; break;
        case 2: target_func = function2; break;
        case 3: target_func = function3; break;
        default:
            std::cerr << "Wrong function index\n";
            return IS_err_WrongFuncIdx;
    }

    Config cfg;
    try {
        cfg = read_config(config_file);
    } catch (const FileLoadException& e) {
        std::cerr << e.what();
        return IS_err_FailedOpenConfig;
    } catch (const ConfigParseException& e) {
        std::cerr << e.what();
        return IS_err_FailedReadingConfig;
    }

    const int max_subintervals = std::max(100, cfg.max_iter * 50);

    const int constexpr qag_key = 6;

    gsl_set_error_handler_off();

    const auto t0 = get_current_time_fenced();

    double res = 0.0;
    double err = 0.0;

    const int status = integrate2D_gsl(
        target_func,
        cfg.x_start, cfg.x_end,
        cfg.y_start, cfg.y_end,
        cfg.abs_err, cfg.rel_err,
        max_subintervals,
        qag_key,
        &res, &err
    );

    const auto t1 = get_current_time_fenced();
    const auto exec_time = t1 - t0;

    const double abs_err_out = std::abs(err);
    const double rel_err_out = safe_rel_err(abs_err_out, res);

    std::cout << std::setprecision(18) << res << "\n";
    std::cout << abs_err_out << "\n";
    std::cout << rel_err_out << "\n";
    std::cout << to_ms(exec_time) << "\n";

    if (status != GSL_SUCCESS || !std::isfinite(res) || !std::isfinite(err)) {
        std::cerr << "Failed to reach desired accuracy (GSL status = " << status << ")\n";
        return IS_err_TooManyIters;
    }

    if (abs_err_out > cfg.abs_err && rel_err_out > cfg.rel_err) {
        std::cerr << "Failed to reach desired accuracy\n";
        return IS_err_TooManyIters;
    }

    return IS_err_OK;
}
