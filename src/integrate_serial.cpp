#include <iostream>
#include <string>
#include <vector>
#include <functional>
#include <cmath>
#include <iomanip>

#include "functions.hpp" 
#include "config_parser.hpp"
#include "time_measurements.hpp"
#include "kahan_summator.hpp"


// ERROR CODES
enum IS_error_codes_t {
    IS_err_OK = 0,
    IS_err_WrongArgs = 1,
    IS_err_WrongFuncIdx = 2,
    IS_err_FailedOpenConfig = 3,
    IS_err_FailedReadingConfig = 5,
    IS_err_TooManyIters = 16,
};


// =====================
// INTEGRATION FUNCTIONS
// =====================
template<typename FuncT>
double integrate(FuncT func, double x_start, double x_end, int steps_x, 
                             double y_start, double y_end, int steps_y) 
{
    KahanSum sum;
    double delta_x = (x_end - x_start) / steps_x;
    double delta_y = (y_end - y_start) / steps_y;

    for(int i = 0; i < steps_x; ++i) {
        double x = x_start + i * delta_x;

        for(int j = 0; j < steps_y; ++j) {
            double y = y_start + j * delta_y;
            sum += (func(x, y));
        }
    }

    return sum * delta_x * delta_y;
}

template<typename FuncT>
double integrate_optimized(FuncT func, double x_start, double x_end, int steps_x, 
                             double y_start, double y_end, int steps_y, double prev_res)
{
    KahanSum sum;
    double delta_x = (x_end - x_start) / steps_x;
    double delta_y = (y_end - y_start) / steps_y;

    // since we don't need to calculate any points with even x AND even y
    // because they have already been calculated in the previous iteration,
    // we only calculate the points with uneven x or uneven y.
    // we do this in two cycles.

    // CYCLE 1:
    // integrate over all points with uneven x and any y
    for(int i = 1; i < steps_x; i+=2) {
        double x = x_start + i * delta_x;

        for(int j = 0; j < steps_y; j+=1) {
            double y = y_start + j * delta_y;
            sum += func(x, y);
        }
    }

    // CYCLE 2:
    // integrate over all points with uneven y BUT even x (to not calculate points from the first cycle again)
    for(int j = 1; j < steps_y; j+=2) {
        double y = y_start + j * delta_y;

        for(int i = 0; i < steps_x; i+=2) {
            double x = x_start + i * delta_x;
            sum += func(x, y);
        }
    }

    return (sum * delta_x * delta_y) + (prev_res / 4.0); // divide by 4 because each rectangle was divided into 4 smaller ones
}

// Code from https://github.com/indrekis/integrate1d_sample/
template<typename func_T>
double integrate1D(func_T func, double x1, double x2, int steps)
{
    KahanSum res;
    // double res = 0;
    double delta_x = (x2 - x1)/steps;
    for(int i = 0; i<steps; ++i) {
        res += func(x1 + i*delta_x);
    }
    return res * delta_x;
}


// ===========================
// MAIN
// ===========================
int main(int argc, char* argv[]) {
    if (argc != 3) {
        std::cerr << "Usage: " << argv[0] << " <func_index> <config_file>\n";
        return IS_err_WrongArgs;
    }

    // ARGUMENT ASSERTIONS
    int func_index = std::stoi(argv[1]);
    std::string config_file = argv[2];

    std::function<double(double, double)> target_func;

    switch (func_index) {
        case 1: target_func = function1; break;
        case 2: target_func = function2; break;
        case 3: target_func = function3; break;
        case 4: break; 
        default:
            std::cerr << "Invalid function index " << func_index << '\n';
            return IS_err_WrongFuncIdx;
    }

    // READ CONFIG
    Config cfg;
    try {
        cfg = read_config(config_file);
    }
    catch(const FileLoadException& e) {
        std::cerr << e.what();
        return IS_err_FailedOpenConfig;
    }
    catch (const ConfigParseException& e) {
        std::cerr << e.what();
        return IS_err_FailedReadingConfig;
    }

    // ===================
    // INITIAL INTEGRATION
    // ===================
    auto start_time = get_current_time_fenced();


    int current_steps_x = cfg.init_steps_x;
    int current_steps_y = cfg.init_steps_y;

    double prev_res;
    if (func_index == 4) {
        prev_res = -integrate1D(function4, cfg.x_start, cfg.x_end, current_steps_x) * 
                    integrate1D(function4, cfg.y_start, cfg.y_end, current_steps_y);
    }
    else {
        prev_res = integrate(target_func, 
                            cfg.x_start, cfg.x_end, current_steps_x,
                            cfg.y_start, cfg.y_end, current_steps_y);
    }
    
    double cur_res = prev_res;
    double abs_err = -1.0; 
    double rel_err = -1.0;

#ifdef PRINT_INTERMEDIATE_STEPS
    std::cout << "Initial result: " << std::setprecision(18) << prev_res 
              << " | Steps: " << current_steps_x << "x" << current_steps_y << '\n';
#endif

    // ============================
    // INTEGRATION REFINEMENT CYCLE
    // ============================
    for (int iter = 0; iter < cfg.max_iter; ++iter) {
        current_steps_x *= 2;
        current_steps_y *= 2;

        if (func_index == 4) {
            cur_res = -integrate1D(function4, cfg.x_start, cfg.x_end, current_steps_x) * 
                               integrate1D(function4, cfg.y_start, cfg.y_end, current_steps_y);
        }
        else {
            cur_res = integrate_optimized(target_func, 
                                cfg.x_start, cfg.x_end, current_steps_x,
                                cfg.y_start, cfg.y_end, current_steps_y, prev_res);
        }
        
        abs_err = std::abs(cur_res - prev_res);
        
        if (std::abs(cur_res) > 1e-14) {
             rel_err = std::abs(abs_err / cur_res);
        } else {
             rel_err = 0.0; 
        }

#ifdef PRINT_INTERMEDIATE_STEPS
        std::cout << "Iter " << iter + 1 << ": " << std::setprecision(18) << cur_res 
                  << " | Steps: " << current_steps_x << "x" << current_steps_y 
                  << " | Abs err: " << abs_err 
                  << " | Rel err: " << rel_err << '\n';
#endif
        // checking abs_err OR rel_err, but not forgetting about the other one
        if ((abs_err < cfg.abs_err && rel_err < 100 * cfg.rel_err) || 
            (rel_err < cfg.rel_err && abs_err < 100 * cfg.abs_err)) {
            break;
        }

        prev_res = cur_res;
    }

    auto finish_time = get_current_time_fenced();
    auto execution_time = finish_time - start_time;

    std::cout << std::setprecision(18) << cur_res << "\n";
    std::cout << abs_err << "\n";
    std::cout << rel_err << "\n";
    std::cout << to_ms(execution_time) << '\n';

    return IS_err_OK;
}
