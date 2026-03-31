#include <functional>
#include <limits>

#include <gsl/gsl_integration.h>
#include <gsl/gsl_errno.h>

#include "time_measurements.hpp"

// documentation - https://www.gnu.org/software/gsl/doc/html/integration.html
enum IS_error_codes_t {
    IS_err_OK = 0,
    IS_err_WrongArgs = 1,
    IS_err_WrongFuncIdx = 2,
    IS_err_FailedOpenConfig = 3,
    IS_err_FailedReadingConfig = 5,
    IS_err_TooManyIters = 16,
};

// in order to avoid copying std::function
struct Gsl1DParams {
    const std::function<double(double)>* f;
};

static double gsl_1d_cast(double x, void* p) {
    auto* params = static_cast<Gsl1DParams*>(p);
    return (*(params->f))(x);
}

static int integrate1D_gsl(
    const std::function<double(double)>& f,
    double start, double end,
    double abs_err, double relative_err,
    int max_subintervals,
    int keys,
    double* result,
    double* error
    ) {
    gsl_integration_workspace* ws = gsl_integration_workspace_alloc(max_subintervals);
    if (!ws) {
        return GSL_ENOMEM;
    }

    Gsl1DParams params{&f};
    gsl_function F;
    F.function = &gsl_1d_cast;
    F.params = &params;

    double res = 0.0;
    double err = 0.0;

    int status = gsl_integration_qag(&F, start, end, abs_err, relative_err,
        max_subintervals, keys, ws, &res, &err);

    gsl_integration_workspace_free(ws);

    if (result) {
        *result = res;
    }

    if (error) {
        *error = err;
    }
    return status;
}

// 2D via nested 1D integrals
struct InnerParams2D {
    const std::function<double(double,double)>* f2d;
    double y;
};

static double inner_x_cast(double x, void* p) {
    auto* ip = static_cast<InnerParams2D*>(p);
    return (*(ip->f2d))(x, ip->y);
}

struct OuterParams2D {
    const std::function<double(double,double)>* f2d;
    double x0;
    double x1;
    double abs_err_inner;
    double rel_err_inner;
    int max_subintervals;
    int qag_key;
};

static double outer_y_cast(double y, void* p) {
    auto* ip = static_cast<OuterParams2D*>(p);

    gsl_integration_workspace* wsx =
        gsl_integration_workspace_alloc(ip->max_subintervals);

    if (!wsx) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    InnerParams2D inner_params{ip->f2d, y};

    gsl_function Fx;
    Fx.function = &inner_x_cast;
    Fx.params = &inner_params;

    double res_x = 0.0;
    double err_x = 0.0;

    int status = gsl_integration_qag(
        &Fx,
        ip->x0, ip->x1,
        ip->abs_err_inner,
        ip->rel_err_inner,
        ip->max_subintervals,
        ip->qag_key,
        wsx,
        &res_x,
        &err_x
    );

    gsl_integration_workspace_free(wsx);

    if (status != GSL_SUCCESS) {
        return std::numeric_limits<double>::quiet_NaN();
    }

    return res_x; // g(y)
}

int integrate2D_gsl(
    const std::function<double(double,double)>& f2d,
    double x0, double x1,
    double y0, double y1,
    double abs_err, double rel_err,
    int max_subintervals,
    int qag_key,
    double* out_res,
    double* out_err
) {
    const double abs_inner = abs_err * 0.1;
    const double rel_inner = rel_err * 0.1;

    gsl_integration_workspace* wsy =
        gsl_integration_workspace_alloc(max_subintervals);

    if (!wsy) {
        return GSL_ENOMEM;
    }

    OuterParams2D op;
    op.f2d = &f2d;
    op.x0 = x0;
    op.x1 = x1;
    op.abs_err_inner = abs_inner;
    op.rel_err_inner = rel_inner;
    op.max_subintervals = max_subintervals;
    op.qag_key = qag_key;

    gsl_function Gy;
    Gy.function = &outer_y_cast;
    Gy.params = &op;

    double res = 0.0;
    double err = 0.0;

    int status = gsl_integration_qag(
        &Gy,
        y0, y1,
        abs_err, rel_err,
        max_subintervals,
        qag_key,
        wsy,
        &res, &err
    );

    gsl_integration_workspace_free(wsy);

    if (out_res) *out_res = res;
    if (out_err) *out_err = err;

    return status;
}
