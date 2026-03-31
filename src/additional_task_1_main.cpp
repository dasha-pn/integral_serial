#include <iostream>
#include <string>
#include <functional>
#include <cmath>
#include <limits>

#include "functions.hpp"
#include "config_parser.hpp"
#include "time_measurements.hpp"
#include "additional_task_1.hpp"

enum IMC_error_codes_t {
    IMC_err_OK = 0,
    IMC_err_WrongArgs = 1,
    IMC_err_WrongFuncIdx = 2,
    IMC_err_FailedOpenConfig = 3,
    IMC_err_FailedReadingConfig = 5,
};

int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <func_index> <config_file>\n";
        return IMC_err_WrongArgs;
    }

    int func_index = std::stoi(argv[1]);
    std::string config_file = argv[2];

    double (*target_func)(double, double) = nullptr;
    switch (func_index) {
        case 1: target_func = function1; break;
        case 2: target_func = function2; break;
        case 3: target_func = function3; break;
        default:
            std::cerr << "Invalid function index " << func_index
                      << " (Monte Carlo supports only 1..3)\n";
            return IMC_err_WrongFuncIdx;
    }

    Config cfg;
    try {
        cfg = read_config(config_file);
    } catch (const FileLoadException& e) {
        std::cerr << e.what();
        return IMC_err_FailedOpenConfig;
    } catch (const ConfigParseException& e) {
        std::cerr << e.what();
        return IMC_err_FailedReadingConfig;
    }

    auto start_time = get_current_time_fenced();

    unsigned long long sx = (cfg.init_steps_x > 0) ? (unsigned long long)cfg.init_steps_x : 1ULL;
    unsigned long long sy = (cfg.init_steps_y > 0) ? (unsigned long long)cfg.init_steps_y : 1ULL;

    double res = 0.0;
    double abs_err = std::numeric_limits<double>::infinity();
    double rel_err = std::numeric_limits<double>::infinity();

    for (int iter = 0; iter < cfg.max_iter; ++iter) {
        unsigned long long samples = sx * sy;

        res = monte_carlo(target_func, cfg, samples, abs_err, rel_err);

#ifdef PRINT_INTERMEDIATE_STEPS
        std::cout << "Iter " << (iter + 1)
                  << " | samples=" << samples
                  << " (" << sx << "x" << sy << ")"
                  << " | res=" << res
                  << " | abs_err=" << abs_err
                  << " | rel_err=" << rel_err
                  << "\n";
#endif

        if ((abs_err < cfg.abs_err && rel_err < 100 * cfg.rel_err) ||
            (rel_err < cfg.rel_err && abs_err < 100 * cfg.abs_err)) {
            break;
        }

        sx *= 2ULL;
        sy *= 2ULL;
    }

    auto finish_time = get_current_time_fenced();
    auto execution_time = finish_time - start_time;

    std::cout << res << "\n";
    std::cout << abs_err << "\n";
    std::cout << rel_err << "\n";
    std::cout << to_ms(execution_time) << "\n";

    return IMC_err_OK;
}
