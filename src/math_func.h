#pragma once
#include <utility>
#include <math.h>

const double PI = 3.14159265358979323846;

struct square {
	double p, q, s;

	std::pair<double, double> x_interval;
	std::pair<double, double> mu_interval;

	square(double p, double q, double s);
	double operator ()(double x, double mu);
};

struct cube {
    double p, q, s;

    std::pair<double, double> x_interval;
    std::pair<double, double> mu_interval;

    cube(double p, double q, double s);
    double operator ()(double x, double mu);
};
struct qwadro {
	double p, q, s;

	std::pair<double, double> x_interval;
	std::pair<double, double> mu_interval;


	qwadro(double p, double q, double s);
	double operator ()(double x, double mu);
};

struct trigon {
	double p, q, s;

	std::pair<double, double> x_interval;
	std::pair<double, double> mu_interval;


	trigon(double p, double q, double s);
	double operator ()(double x, double mu);
};
