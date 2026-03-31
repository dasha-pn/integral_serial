# Lab work 2: Serial Integration
Authors (team): [Kyrylo Omelianchuk](github.com/kyrylo-om), [Daryna Shevchuk](github.com/dasha-pn)<br>
## Prerequisites

cmake\
GCC\
python 3.13.3

## Compilation

```
./compile.sh
```
for info:
```
./compile.sh -h
```

## Usage

```
./bin/integrate_serial   # run executable for the main task
./bin/integrate_monte_carlo   # run executable for the additional Monte Carlo task (there is specific files for this additional task: func1_monte, func2_monte, func3_monte. it is the same representation of the 3 function in the task, just changed steps and max_iter due to the features of the idea of monte carlo)
./bin/integrate_gsl    # run executable for the additional task GSL

./scripts/test_integral_serial.py   # run UCU auto tests
./scripts/autolaunch.py   # auto run programs, -h for info
```

## Results

Read in `report.md`

# Additional tasks
- Реалізувати цю задачу з використанням методу Монте-Карло, без використання сторонніх бібліотек.
- Реалізувати цю задачу з використанням GSL (GNU Scientific Library): Numerical Integration.
- Дослідити залежність часу виконання від особливостей процесора
- Проінтегрувати додаткову функцію із розділу 2.2.4 із точністю, кращою за 0.1%.
- Реалізувати обчислення інтегралу та функції, що інтегрується, з використанням методів підвищення точності, описаних в посиланнях із розділу 2.3.3.

