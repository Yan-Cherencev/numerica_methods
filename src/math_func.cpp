#include "math_func.h"

square::square(double p, double q, double s):p(p),q(q),s(s){
	x_interval = { p - 3 * s, p + 3*s };
	mu_interval = { q - s * s, q + 4 * s * s };
}

double square::operator()(double x, double mu){
	return (x-p)*(x-p) - (mu-q);
}

cube::cube(double p, double q, double s):p(p),q(q),s(s){
	x_interval = { p - 4 * s, p + 4*s };
	mu_interval = { q - 2.5*s * s*s, q + 2.5 * s * s*s };
}

double cube::operator()(double x, double mu){
	return (x-p)*(x-p)*(x-p) - 3*s*s*(x-p)+mu-q;
}

qwadro::qwadro(double p, double q, double s):p(p),q(q),s(s){
	x_interval = { p - 2 * s, p + 2 * s };
	double s2 = s * s;
	mu_interval = { q - 0.5*s2*s2, q + 1.5 * s2*s2 };
}

double qwadro::operator()(double x, double mu){
	double temp = (x - p) * (x - p);
	return temp*temp - 2*s*s*temp+mu-q;
}

trigon::trigon(double p, double q, double s):p(p),q(q),s(s){
	x_interval = { p - 2 * PI * s, p + 2 * PI * s };
	mu_interval = { q - 1.2,q+1.2 };
}

double trigon::operator()(double x, double mu){
	return cos((x-p)/s) - (mu-q);
}