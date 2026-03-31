#include <complex>

// code from https://habr.com/en/articles/525090/
class KahanSum {
    double s = 0.0; // sum
    double c = 0.0; // compensation

    /* this only works if |a| > |b|, but in our case a (the sum) will be greater
    than what's being added to it most of the time so it's ok */
    double two_sum (double &t, double a, double b) {
        double s = a+b; // naive sum, which can be inaccurate

        t = b-(s-a); // calculate the error of the previous calculation (tail)
        return s;
    }

    public:
        KahanSum& operator+=(double x) {
#ifndef NO_KAHAN
            double y = x + c; // add the tail of previous addition to this value
            s = two_sum(c, s, y);
#else
            s += x;
#endif
            return *this;
        }

        operator double() const {
            return s;
        }
};
