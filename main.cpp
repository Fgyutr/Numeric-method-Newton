#include <iostream>
#include <string>
#include <vector>
#include <cmath>
#include <iomanip>
#include <regex>
#include <sstream>

using namespace std;

// Структура для хранения коэффициентов многочлена
struct Term {
    double coefficient;
    int power;
    
    Term(double coeff = 0, int pow = 0) : coefficient(coeff), power(pow) {}
};

class PolynomialSolver {
private:
    vector<Term> terms;
    const double h = 0.01; // шаг для численного дифференцирования
    const int maxIterations = 100;

public:
    // Вычисление значения многочлена
    double evaluate(double x) const {
        double result = 0.0;
        for (const auto& term : terms) {
            result += term.coefficient * pow(x, term.power);
        }
        return result;
    }
    
    // Первая производная (численно)
    double derivative(double x) const {
        return (evaluate(x + h) - evaluate(x - h)) / (2 * h);
    }
    
    // Вторая производная (численно)
    double secondDerivative(double x) const {
        return (evaluate(x + h) - 2 * evaluate(x) + evaluate(x - h)) / (h * h);
    }
    
    // Парсинг строки с многочленом
    bool parsePolynomial(const string& input) {
        terms.clear();
        
        // Регулярное выражение для парсинга термов вида: [+-]?число[x[степень]?]?
        regex termRegex(R"([+-]?\d*\.?\d*x?\d*)");
        sregex_iterator iter(input.begin(), input.end(), termRegex);
        sregex_iterator end;
        
        string normalizedInput = input;
        // Убираем пробелы
        normalizedInput.erase(remove(normalizedInput.begin(), normalizedInput.end(), ' '), 
                            normalizedInput.end());
        
        // Простой парсер для формата вида: 15x3+10x2+5x1+10
        return parseSimpleFormat(normalizedInput);
    }
    
private:
    bool parseSimpleFormat(const string& input) {
        string current = "";
        bool isNegative = false;
        
        for (size_t i = 0; i < input.length(); i++) {
            char c = input[i];
            
            if (c == '+' || c == '-') {
                if (!current.empty()) {
                    if (!parseTerm(current, isNegative)) return false;
                    current = "";
                }
                isNegative = (c == '-');
            } else {
                current += c;
            }
        }
        
        if (!current.empty()) {
            if (!parseTerm(current, isNegative)) return false;
        }
        
        return !terms.empty();
    }
    
    bool parseTerm(const string& term, bool negative) {
        if (term.empty()) return true;
        
        double coeff = 1.0;
        int power = 0;
        
        size_t xPos = term.find('x');
        
        if (xPos == string::npos) {
            // Константа
            try {
                coeff = stod(term);
                power = 0;
            } catch (...) {
                return false;
            }
        } else {
            // Коэффициент
            if (xPos > 0) {
                try {
                    string coeffStr = term.substr(0, xPos);
                    coeff = coeffStr.empty() ? 1.0 : stod(coeffStr);
                } catch (...) {
                    return false;
                }
            }
            
            // Степень
            if (xPos + 1 < term.length()) {
                try {
                    string powerStr = term.substr(xPos + 1);
                    power = powerStr.empty() ? 1 : stoi(powerStr);
                } catch (...) {
                    return false;
                }
            } else {
                power = 1;
            }
        }
        
        if (negative) coeff = -coeff;
        terms.push_back(Term(coeff, power));
        return true;
    }

public:
    // Поиск интервала с корнем
    pair<double, double> findRootInterval(double start = -10, double end = 10, double step = 0.1) {
        for (double x = start; x < end; x += step) {
            double f1 = evaluate(x);
            double f2 = evaluate(x + step);
            
            if (f1 * f2 < 0) {
                return make_pair(x, x + step);
            }
        }
        return make_pair(0, 0); // Не найден
    }
    
    // Метод хорд
    double chordMethod(double a, double b, double eps, int& iterations) {
        iterations = 0;
        double x = a;
        
        for (int i = 0; i < maxIterations; i++) {
            iterations++;
            double fa = evaluate(a);
            double fb = evaluate(b);
            
            if (abs(fb - fa) < 1e-12) break; // Избежание деления на ноль
            
            double xNew = a - fa * (a - b) / (fa - fb);
            
            if (abs(xNew - x) < eps) {
                return xNew;
            }
            
            if (evaluate(a) * evaluate(xNew) < 0) {
                b = xNew;
            } else {
                a = xNew;
            }
            x = xNew;
        }
        
        return x;
    }
    
    // Метод Ньютона
    double newtonMethod(double x0, double eps, int& iterations) {
        iterations = 0;
        double x = x0;
        
        for (int i = 0; i < maxIterations; i++) {
            iterations++;
            double fx = evaluate(x);
            double dfx = derivative(x);
            
            if (abs(dfx) < 1e-12) break; // Избежание деления на ноль
            
            double xNew = x - fx / dfx;
            
            if (abs(xNew - x) < eps) {
                return xNew;
            }
            x = xNew;
        }
        
        return x;
    }
    
    // Метод простых итераций
    double iterationMethod(double x0, double eps, int& iterations) {
        iterations = 0;
        double x = x0;
        double M = 1.01 * abs(derivative(x0)); // Параметр сходимости
        
        if (M == 0) M = 1.0;
        
        for (int i = 0; i < maxIterations; i++) {
            iterations++;
            double xNew = x - evaluate(x) / M;
            
            if (abs(xNew - x) < eps) {
                return xNew;
            }
            x = xNew;
        }
        
        return x;
    }
    
    // Вывод информации о многочлене
    void printPolynomial() const {
        cout << "Многочлен: ";
        bool first = true;
        
        for (const auto& term : terms) {
            if (!first && term.coefficient > 0) cout << "+";
            
            if (term.power == 0) {
                cout << term.coefficient;
            } else if (term.power == 1) {
                if (term.coefficient == 1) cout << "x";
                else if (term.coefficient == -1) cout << "-x";
                else cout << term.coefficient << "x";
            } else {
                if (term.coefficient == 1) cout << "x^" << term.power;
                else if (term.coefficient == -1) cout << "-x^" << term.power;
                else cout << term.coefficient << "x^" << term.power;
            }
            first = false;
        }
        cout << endl;
    }
};

int main() {
    setlocale(LC_ALL, "Russian");
    
    PolynomialSolver solver;
    string function;
    double eps;
    int choice;
    
    cout << "=== Численные методы решения уравнений ===" << endl;
    cout << "Пример ввода: 15x3+10x2+5x1+10 или 2x2-3x1+1" << endl;
    cout << "Введите многочлен: ";
    getline(cin, function);
    
    if (!solver.parsePolynomial(function)) {
        cout << "Ошибка парсинга функции!" << endl;
        return 1;
    }
    
    solver.printPolynomial();
    
    cout << "Введите точность (eps): ";
    cin >> eps;
    
    cout << "1) Автоматический поиск интервала" << endl;
    cout << "2) Ручной ввод интервала" << endl;
    cout << "Выберите: ";
    cin >> choice;
    
    double a, b;
    
    if (choice == 1) {
        auto interval = solver.findRootInterval();
        a = interval.first;
        b = interval.second;
        
        if (a == b) {
            cout << "Автоматический поиск не дал результатов. Введите интервал вручную." << endl;
            choice = 2;
        } else {
            cout << "Найден интервал: [" << a << ", " << b << "]" << endl;
        }
    }
    
    if (choice == 2) {
        cout << "Введите левую границу интервала: ";
        cin >> a;
        cout << "Введите правую границу интервала: ";
        cin >> b;
        
        if (solver.evaluate(a) * solver.evaluate(b) >= 0) {
            cout << "Предупреждение: на концах интервала функция имеет одинаковые знаки!" << endl;
        }
    }
    
    cout << "\n=== РЕЗУЛЬТАТЫ ===" << endl;
    cout << fixed << setprecision(6);
    
    // Информация об интервале
    cout << "Интервал: [" << a << ", " << b << "]" << endl;
    cout << "f(" << a << ") = " << solver.evaluate(a) << endl;
    cout << "f(" << b << ") = " << solver.evaluate(b) << endl;
    cout << "f'(" << a << ") = " << solver.derivative(a) << endl;
    cout << "f'(" << b << ") = " << solver.derivative(b) << endl;
    cout << "f''(" << a << ") = " << solver.secondDerivative(a) << endl;
    cout << "f''(" << b << ") = " << solver.secondDerivative(b) << endl;
    
    // Метод хорд
    int chordIter, newtonIter, iterIter;
    double chordRoot = solver.chordMethod(a, b, eps, chordIter);
    
    cout << "\n--- Метод хорд ---" << endl;
    cout << "Корень: " << chordRoot << endl;
    cout << "Итераций: " << chordIter << endl;
    cout << "f(корень) = " << solver.evaluate(chordRoot) << endl;
    
    // Метод Ньютона
    double startPoint = (abs(solver.evaluate(a) * solver.secondDerivative(a)) > 0) ? a : b;
    double newtonRoot = solver.newtonMethod(startPoint, eps, newtonIter);
    
    cout << "\n--- Метод Ньютона ---" << endl;
    cout << "Начальная точка: " << startPoint << endl;
    cout << "Корень: " << newtonRoot << endl;
    cout << "Итераций: " << newtonIter << endl;
    cout << "f(корень) = " << solver.evaluate(newtonRoot) << endl;
    
    // Метод простых итераций
    double iterRoot = solver.iterationMethod(startPoint, eps, iterIter);
    
    cout << "\n--- Метод простых итераций ---" << endl;
    cout << "Начальная точка: " << startPoint << endl;
    cout << "Корень: " << iterRoot << endl;
    cout << "Итераций: " << iterIter << endl;
    cout << "f(корень) = " << solver.evaluate(iterRoot) << endl;
    
    cout << "\n=== СРАВНЕНИЕ МЕТОДОВ ===" << endl;
    cout << "Метод хорд:      " << chordIter << " итераций, корень = " << chordRoot << endl;
    cout << "Метод Ньютона:   " << newtonIter << " итераций, корень = " << newtonRoot << endl;
    cout << "Метод итераций:  " << iterIter << " итераций, корень = " << iterRoot << endl;
    
    return 0;
}