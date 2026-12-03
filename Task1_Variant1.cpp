#include <iostream>
#include <vector>
#include <random>
#include <iomanip>
#include <cmath>
#include <algorithm>
#include <limits>
#include <omp.h>

#ifdef _WIN32
#include <windows.h>
#endif

// Захист від некоректного вводу
int readInt(const std::string& prompt, int minVal, int maxVal) {
    int value;
    while (true) {
        std::cout << prompt;
        if (std::cin >> value && value >= minVal && value <= maxVal) {
            return value;
        }
        std::cout << "[Помилка] Введіть ціле число від " << minVal << " до " << maxVal << ".\n";
        std::cin.clear();
        std::cin.ignore((std::numeric_limits<std::streamsize>::max)(), '\n');
    }
}

// Варіант 1: C[i] = 2.0 + 1.5*A[i] - 0.8*B[i] + (2.0*B[i]^2 - 1.0)*A[i] + 0.3
inline double calcVariant1(double a, double b) {
    return 2.0 + 1.5 * a - 0.8 * b + (2.0 * b * b - 1.0) * a + 0.3;
}

// Послідовне обчислення (індексація 1..n)
double runSequential(const std::vector<double>& A, const std::vector<double>& B,
    std::vector<double>& C, double& checksum) {
    int n = static_cast<int>(A.size()) - 1;
    double sum = 0.0;
    double tStart = omp_get_wtime();
    for (int i = 1; i <= n; ++i) {
        C[i] = calcVariant1(A[i], B[i]);
        sum += C[i];
    }
    double tEnd = omp_get_wtime();
    checksum = sum;
    return (tEnd - tStart) * 1000.0;
}

// Паралельне обчислення (OpenMP, індексація 1..n)
double runParallel(const std::vector<double>& A, const std::vector<double>& B,
    std::vector<double>& C, int numThreads, double& checksum) {
    int n = static_cast<int>(A.size()) - 1;
    double sum = 0.0;
    double tStart = omp_get_wtime();
#pragma omp parallel for num_threads(numThreads) schedule(static) reduction(+:sum)
    for (int i = 1; i <= n; ++i) {
        C[i] = calcVariant1(A[i], B[i]);
        sum += C[i];
    }
    double tEnd = omp_get_wtime();
    checksum = sum;
    return (tEnd - tStart) * 1000.0;
}

int main() {
#ifdef _WIN32
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
#endif

    std::cout << "=================================================================\n";
    std::cout << "  Лабораторна робота №3 | Завдання 1 (Варіант 1)\n";
    std::cout << "  C[i] = 2.0 + 1.5*A[i] - 0.8*B[i] + (2.0*B[i]^2 - 1.0)*A[i] + 0.3\n";
    std::cout << "  Доступно логічних потоків CPU: " << omp_get_max_threads() << "\n";
    std::cout << "=================================================================\n";

    int threads1 = readInt("Введіть першу кількість потоків (напр. 4): ", 2, 64);
    int threads2 = readInt("Введіть другу кількість потоків (напр. 8): ", 2, 64);

    std::vector<int> sizes = { 10000, 100000, 1000000 };

    // Чесна ініціалізація генератора випадкових чисел через std::random_device
    std::random_device rd;
    std::mt19937 gen(rd());
    std::uniform_real_distribution<double> dist(-5.0, 5.0);

    for (int n : sizes) {
        std::cout << "\n-----------------------------------------------------------------\n";
        std::cout << "РОЗМІРНІСТЬ МАСИВІВ N = " << n << "\n";
        std::cout << "-----------------------------------------------------------------\n";

        double tInitStart = omp_get_wtime();
        // Виділяємо n + 1 елементів для роботи з індексами 1..n
        std::vector<double> A(n + 1, 0.0), B(n + 1, 0.0), C_seq(n + 1, 0.0), C_par1(n + 1, 0.0), C_par2(n + 1, 0.0);
        for (int i = 1; i <= n; ++i) {
            A[i] = dist(gen);
            B[i] = dist(gen);
        }
        double tInitMs = (omp_get_wtime() - tInitStart) * 1000.0;

        double sumSeq = 0.0, sumPar1 = 0.0, sumPar2 = 0.0;
        double timeSeq = runSequential(A, B, C_seq, sumSeq);
        double timePar1 = runParallel(A, B, C_par1, threads1, sumPar1);
        double timePar2 = runParallel(A, B, C_par2, threads2, sumPar2);

        double maxDiff = 0.0;
        for (int i = 1; i <= n; ++i) {
            maxDiff = (std::max)(maxDiff, std::fabs(C_seq[i] - C_par2[i]));
        }

        std::cout << std::fixed << std::setprecision(6);
        std::cout << "[Перші 3 елементи для перевірки на калькуляторі]:\n";
        for (int i = 1; i <= 3; ++i) {
            std::cout << "  i=" << i << " | A[" << i << "]=" << std::setw(10) << A[i]
                << ", B[" << i << "]=" << std::setw(10) << B[i]
                << " => C_seq[" << i << "]=" << std::setw(11) << C_seq[i]
                << " | C_par[" << i << "]=" << std::setw(11) << C_par2[i] << "\n";
        }
        std::cout << "  Підстановка для i=1: 2.0 + 1.5*(" << A[1] << ") - 0.8*(" << B[1]
            << ") + (2.0*(" << B[1] << ")^2 - 1.0)*(" << A[1] << ") + 0.3 = "
            << C_seq[1] << "\n";

        std::cout << "\n[Контрольні суми (Checksum)]:\n";
        std::cout << "  Послідовна:               " << std::setprecision(4) << sumSeq << "\n";
        std::cout << "  Паралельна (" << threads1 << " потоків):  " << sumPar1 << "\n";
        std::cout << "  Паралельна (" << threads2 << " потоків):  " << sumPar2 << "\n";
        std::cout << "  Макс. похибка C[i]:       " << std::scientific << maxDiff << std::fixed << "\n";

        double s1 = (timePar1 > 0) ? (timeSeq / timePar1) : 0.0;
        double e1 = (s1 / threads1) * 100.0;
        double s2 = (timePar2 > 0) ? (timeSeq / timePar2) : 0.0;
        double e2 = (s2 / threads2) * 100.0;

        std::cout << "\n[Час виконання (заповнення масивів: " << std::setprecision(3) << tInitMs << " мс)]:\n";
        std::cout << "+---------------------------+---------------+---------------+----------------+\n";
        std::cout << "| Режим виконання           | Час (мс)      | Прискорення S | Ефективність E |\n";
        std::cout << "+---------------------------+---------------+---------------+----------------+\n";
        std::cout << "| Послідовний (1 потік)     | " << std::setw(13) << timeSeq << " | " << std::setw(13) << 1.000 << " | " << std::setw(13) << 100.0 << "% |\n";
        std::cout << "| Паралельний (" << std::setw(2) << threads1 << " потоків)  | " << std::setw(13) << timePar1 << " | " << std::setw(13) << s1 << " | " << std::setw(13) << e1 << "% |\n";
        std::cout << "| Паралельний (" << std::setw(2) << threads2 << " потоків)  | " << std::setw(13) << timePar2 << " | " << std::setw(13) << s2 << " | " << std::setw(13) << e2 << "% |\n";
        std::cout << "+---------------------------+---------------+---------------+----------------+\n";
    }

    return 0;
}