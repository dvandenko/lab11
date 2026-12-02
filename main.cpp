#include <iostream>
#include <string>
#include <iomanip>
#include <algorithm>
#include <cmath>

using namespace std;

class Telement {
protected:
    Telement* left;
    Telement* right;

    Telement(Telement* l, Telement* r) : left(l), right(r) {}

public:
    virtual ~Telement() {
        delete left;
        delete right;
    }

    virtual double rezult() const = 0;
    virtual Telement* copy() const = 0;
    virtual Telement* differ() const = 0;
    virtual string toString() const = 0;

    virtual void set_var(double X, double Y = 0.0) {
        if (left) left->set_var(X, Y);
        if (right) right->set_var(X, Y);
    }
};

class Real : public Telement {
private:
    double f;

public:
    Real(double F) : Telement(nullptr, nullptr), f(F) {}

    double rezult() const override {
        return f;
    }

    Telement* copy() const override {
        return new Real(f);
    }

    Telement* differ() const override {
        return new Real(0.0);
    }

    string toString() const override {
        if (f == (int)f) return to_string((int)f);
        string s = to_string(f);
        s.erase(s.find_last_not_of('0') + 1, string::npos);
        if (s.back() == '.') s.pop_back();
        return s;
    }
};

class Var : public Telement {
private:
    string name;
    double val;

public:
    Var(string N = "x", double V = 0.0) : Telement(nullptr, nullptr), name(N), val(V) {}

    double rezult() const override {
        return val;
    }

    Telement* copy() const override {
        return new Var(name, val);
    }

    Telement* differ() const override {
        return new Real(name == "x" ? 1.0 : 0.0);
    }

    string toString() const override {
        return name;
    }

    void set_var(double X, double Y = 0.0) override {
        if (name == "x") val = X;
        else if (name == "y") val = Y;
    }
};

class Plus : public Telement {
public:
    Plus(Telement* l, Telement* r) : Telement(l, r) {}

    double rezult() const override {
        return left->rezult() + right->rezult();
    }

    Telement* copy() const override {
        return new Plus(left->copy(), right->copy());
    }

    Telement* differ() const override {
        return new Plus(left->differ(), right->differ());
    }

    string toString() const override {
        return "(" + left->toString() + "+" + right->toString() + ")";
    }
};

class Minus : public Telement {
public:
    Minus(Telement* l, Telement* r) : Telement(l, r) {}

    double rezult() const override {
        return left->rezult() - right->rezult();
    }

    Telement* copy() const override {
        return new Minus(left->copy(), right->copy());
    }

    Telement* differ() const override {
        return new Minus(left->differ(), right->differ());
    }

    string toString() const override {
        return "(" + left->toString() + "-" + right->toString() + ")";
    }
};

class Mult : public Telement {
public:
    Mult(Telement* l, Telement* r) : Telement(l, r) {}

    double rezult() const override {
        return left->rezult() * right->rezult();
    }

    Telement* copy() const override {
        return new Mult(left->copy(), right->copy());
    }

    Telement* differ() const override {
        return new Plus(new Mult(left->differ(), right->copy()), new Mult(left->copy(), right->differ()));
    }

    string toString() const override {
        return "(" + left->toString() + "*" + right->toString() + ")";
    }
};

class Div : public Telement {
public:
    Div(Telement* l, Telement* r) : Telement(l, r) {}

    double rezult() const override {
        return left->rezult() / right->rezult();
    }

    Telement* copy() const override {
        return new Div(left->copy(), right->copy());
    }

    Telement* differ() const override {
        return new Div(
            new Minus(new Mult(left->differ(), right->copy()), new Mult(left->copy(), right->differ())),
            new Mult(right->copy(), right->copy())
        );
    }

    string toString() const override {
        return "(" + left->toString() + "/" + right->toString() + ")";
    }
};

class Cos;

class Sin : public Telement {
public:
    Sin(Telement* arg) : Telement(arg, nullptr) {}

    double rezult() const override {
        return sin(left->rezult());
    }

    Telement* copy() const override {
        return new Sin(left->copy());
    }

    Telement* differ() const override;

    string toString() const override {
        return "sin(" + left->toString() + ")";
    }
};

class Cos : public Telement {
public:
    Cos(Telement* arg) : Telement(arg, nullptr) {}

    double rezult() const override {
        return cos(left->rezult());
    }

    Telement* copy() const override {
        return new Cos(left->copy());
    }

    Telement* differ() const override {
        return new Mult(new Real(-1.0), new Mult(new Sin(left->copy()), left->differ()));
    }

    string toString() const override {
        return "cos(" + left->toString() + ")";
    }
};

Telement* Sin::differ() const {
    return new Mult(new Cos(left->copy()), left->differ());
}

string removeSpaces(string s) {
    s.erase(remove(s.begin(), s.end(), ' '), s.end());
    return s;
}

int findFromEndOutsideBrackets(const string& s, char op) {
    int depth = 0;
    for (int i = (int)s.length() - 1; i >= 0; --i) {
        if (s[i] == ')') depth++;
        else if (s[i] == '(') depth--;
        else if (depth == 0 && s[i] == op && i > 0) {
            return i;
        }
    }
    return -1;
}

Telement* form(string s) {
    s = removeSpaces(s);

    while (s.length() >= 2 && s.front() == '(' && s.back() == ')') {
        int depth = 0;
        bool fullWrap = true;
        for (size_t i = 0; i < s.length() - 1; ++i) {
            if (s[i] == '(') depth++;
            else if (s[i] == ')') depth--;
            if (depth == 0) {
                fullWrap = false;
                break;
            }
        }
        if (fullWrap) s = s.substr(1, s.length() - 2);
        else break;
    }

    int p = findFromEndOutsideBrackets(s, '+');
    if (p != -1) {
        return new Plus(form(s.substr(0, p)), form(s.substr(p + 1)));
    }

    p = findFromEndOutsideBrackets(s, '-');
    if (p != -1) {
        return new Minus(form(s.substr(0, p)), form(s.substr(p + 1)));
    }

    p = findFromEndOutsideBrackets(s, '*');
    if (p != -1) {
        return new Mult(form(s.substr(0, p)), form(s.substr(p + 1)));
    }

    p = findFromEndOutsideBrackets(s, '/');
    if (p != -1) {
        return new Div(form(s.substr(0, p)), form(s.substr(p + 1)));
    }

    if (s.rfind("sin(", 0) == 0 && s.back() == ')') {
        return new Sin(form(s.substr(4, s.length() - 5)));
    }
    if (s.rfind("cos(", 0) == 0 && s.back() == ')') {
        return new Cos(form(s.substr(4, s.length() - 5)));
    }

    if (s == "x") return new Var("x");
    if (s == "y") return new Var("y");

    return new Real(stod(s));
}

int main() {
    string exprT, exprY, exprS;
    int digits = 4;

    cout << "=== Rocket Flight Interpreter (Derivatives) ===" << endl;
    cout << "Operations: +, -, *, /, sin(x), cos(x), variables 'x' (time) and 'y' (distance)." << endl << endl;

    cout << "Enter expression for time (x): ";
    getline(cin, exprT);

    cout << "Enter expression for distance to Earth (y, or 0 if unused): ";
    getline(cin, exprY);

    cout << "Enter expression for rocket path S(x, y): ";
    getline(cin, exprS);

    cout << "Enter precision (decimal places): ";
    cin >> digits;

    Telement* treeX = form(exprT);
    Telement* treeY = form(exprY);
    double valX = treeX->rezult();
    double valY = treeY->rezult();

    Telement* f = form(exprS);
    Telement* f1 = f->differ();
    Telement* f2 = f1->differ();
    Telement* f3 = f2->differ();

    f->set_var(valX, valY);
    f1->set_var(valX, valY);
    f2->set_var(valX, valY);
    f3->set_var(valX, valY);

    cout << fixed << setprecision(digits);
    cout << "\n--- Numeric Results ---" << endl;
    cout << "Time (x) = " << valX << endl;
    cout << "Distance (y) = " << valY << endl;
    cout << "Path S(x, y) = " << f->rezult() << endl;
    cout << "Velocity S'(x) = " << f1->rezult() << endl;
    cout << "Acceleration S''(x) = " << f2->rezult() << endl;
    cout << "Jerk S'''(x) = " << f3->rezult() << endl;

    cout << "\n--- Analytical Derivatives (Exercise 4) ---" << endl;
    cout << "S(x, y) = " << f->toString() << endl;
    cout << "S'(x)   = " << f1->toString() << endl;
    cout << "S''(x)  = " << f2->toString() << endl;

    delete treeX;
    delete treeY;
    delete f;
    delete f1;
    delete f2;
    delete f3;

    return 0;
}