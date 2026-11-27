#pragma once
#include <cmath>
#include <iostream>
#include <optional>

#include <Eigen/Core>

#include "linear_solvers.h"

//using vec = Eigen::VectorXd;   
//using matrix = Eigen::MatrixXd;
//using index = Eigen::Index;

enum class RESULT {
	SUCCESS,
	ITER_LIMIT,
	INCORRECT_INPUT,
	NON_FINITE,
	SINGULAR_JACOBIAN,
	STAGNATION,
	ERROR
};

inline std::ostream& operator<<(std::ostream& os, const RESULT& res) {
	switch (res) {
		case RESULT::SUCCESS:           return os << "SUCCESS";
		case RESULT::ITER_LIMIT:        return os << "ITER_LIMIT";
		case RESULT::INCORRECT_INPUT:   return os << "INCORRECT_INPUT";
		case RESULT::NON_FINITE:        return os << "NON_FINITE";
		case RESULT::SINGULAR_JACOBIAN: return os << "SINGULAR_JACOBIAN";
		case RESULT::STAGNATION:        return os << "STAGNATION";
		case RESULT::ERROR:             return os << "ERROR";
		default:                        return os << "UNKNOWN";
	}
}

struct structed_result {
	RESULT res;
	index iter_count = 0;                
	double last_delta = 0;               // ||delta||_inf последнего посчитанного шага
	std::optional<double> discrepancy;   // ||F(x)||_inf в возвращённой точке (если конечна)
	std::optional<vec> decision;         // последнее приближение 
};

class newton_matrix {
	double eps_x;
	double eps_y;
	double h;
	index max_iter;

	double eps_pivot;
	static structed_result make(RESULT res, index iter, const vec& x, double last_delta, std::optional<double> discrepancy = std::nullopt) {
		structed_result r;
		r.res = res;
		r.iter_count = iter;
		r.last_delta = last_delta;
		r.discrepancy = discrepancy;
		r.decision = x;
		return r;
	}

public:
	newton_matrix(double eps_x = 0.00001, double eps_y = 0.00001, double h = 0.000001, index max_iter = 100, double eps_pivot = 0.000000000001)
		: eps_x(eps_x), eps_y(eps_y), h(h), max_iter(max_iter),	eps_pivot(eps_pivot) {}

	template <typename func>
	static matrix jacoby(const func& f, const vec& x, double h) {
		const index n = x.size();

		matrix J(n, n);
		for (index i = 0; i < n; i++) {
			vec xp = x, xn = x;
			xp[i] += h;
			xn[i] -= h;

			J.col(i) = (f(xp) - f(xn)) / (2 * h);
		}
		return J;
	}

	static double norm(const vec& m) {
		double max = 0;
		for (index i = 0; i < m.size(); ++i) {
			if (std::abs(m[i]) > max) {
				max = std::abs(m[i]);
			}
		}
		return max;
	}

	static bool isfinite(const vec& v) {
		for (index i = 0; i < v.size(); ++i) {
			if (!std::isfinite(v[i])) {
				return false;
			}
		}
		return true;
	}

	template <typename func>
	structed_result operator()(const func& f, const vec& x0) const {
		vec x = x0;

		if (x.size() == 0 || h <= 0 || eps_x <= 0 || eps_y <= 0 || max_iter <= 0) {
			return make(RESULT::INCORRECT_INPUT, 0, x, 0);
		}
		if (!isfinite(x)) {
			return make(RESULT::NON_FINITE, 0, x, 0);
		}

		vec f_x = f(x);
		if (f_x.size() != x.size()) {
			return make(RESULT::INCORRECT_INPUT, 0, x, 0);
		}
		if (!isfinite(f_x)) {
			return make(RESULT::NON_FINITE, 0, x, 0);
		}

		lup_solver solv(eps_pivot);
		double last_d = 0;
		for (index iter = 0; iter < max_iter; ++iter) {
			const double normulus = norm(f_x);
			if (normulus < eps_y) {
				return make(RESULT::SUCCESS, iter, x, last_d, normulus);
			}

			matrix J = jacoby(f, x, h);
			if (!J.allFinite()) {
				return make(RESULT::NON_FINITE, iter, x, last_d, normulus);
			}

			auto check = solv.factorize(J);
			if (check != lup_status::SUCCESS) {
				switch (check) {
					case lup_status::NON_FINITE: { return make(RESULT::NON_FINITE, iter, x, last_d, normulus); }
					case lup_status::NOT_SQUARE: { return make(RESULT::INCORRECT_INPUT, iter, x, last_d, normulus); }
					case lup_status::SINGULAR:   { return make(RESULT::SINGULAR_JACOBIAN, iter, x, last_d, normulus); }
					default:                     { return make(RESULT::ERROR, iter, x, last_d, normulus); }
				}
			}

			vec delta = solv.solve(-f_x);
			if (delta.size() != x.size()) {
				return make(RESULT::ERROR, iter, x, last_d, normulus);
			}
			if (!delta.allFinite()) {
				return make(RESULT::SINGULAR_JACOBIAN, iter, x, last_d, normulus);
			}

			last_d = norm(delta);

			vec x_new = x + delta;
			vec f_new = f(x_new);
			if (!isfinite(f_new)) {
				return make(RESULT::NON_FINITE, iter + 1, x_new, last_d);
			}

			const double r_new = norm(f_new);
			if (last_d < eps_x) {
				return make(r_new < eps_y ? RESULT::SUCCESS : RESULT::STAGNATION, iter + 1, x_new, last_d, r_new);
			}

			x = x_new;
			f_x = f_new;
		}

		return make(RESULT::ITER_LIMIT, max_iter, x, last_d, norm(f_x));
	}
};









//#pragma once
//#include <cmath>
//#include <iostream>
//#include <optional>
//
//#include <Eigen/Core>
//#include <Eigen/LU>   
//
//#include "linear_solvers.h"
//
//using vec = Eigen::VectorXd;   
//using matrix = Eigen::MatrixXd;
//using index = Eigen::Index;
//
//enum class RESULT {
//	SUCCESS,
//	ITER_LIMIT,
//	INCORRECT_INPUT,
//	NON_FINITE,
//	SINGULAR_JACOBIAN,
//	STAGNATION,
//	ERROR
//};
//
//inline std::ostream& operator<<(std::ostream& os, const RESULT& res) {
//	switch (res) {
//		case RESULT::SUCCESS:           return os << "SUCCESS";
//		case RESULT::ITER_LIMIT:        return os << "ITER_LIMIT";
//		case RESULT::INCORRECT_INPUT:   return os << "INCORRECT_INPUT";
//		case RESULT::NON_FINITE:        return os << "NON_FINITE";
//		case RESULT::SINGULAR_JACOBIAN: return os << "SINGULAR_JACOBIAN";
//		case RESULT::STAGNATION:        return os << "STAGNATION";
//		case RESULT::ERROR:             return os << "ERROR";
//		default:                        return os << "UNKNOWN";
//	}
//}
//
//struct structed_result {
//	RESULT res;
//	index iter_count = 0;                
//	double last_delta = 0;               // ||delta||_inf последнего посчитанного шага
//	std::optional<double> discrepancy;   // ||F(x)||_inf в возвращённой точке (если конечна)
//	std::optional<vec> decision;         // последнее приближение 
//};
//
//class newton_matrix {
//	double eps_x;
//	double eps_y;
//	double h;
//	index max_iter;
//
//	
//	static structed_result make(RESULT res, index iter, const vec& x, double last_delta, std::optional<double> discrepancy = std::nullopt) {
//		structed_result r;
//		r.res = res;
//		r.iter_count = iter;
//		r.last_delta = last_delta;
//		r.discrepancy = discrepancy;
//		r.decision = x;
//		return r;
//	}
//
//public:
//	newton_matrix(double eps_x = 0.00001, double eps_y = 0.00001, double h = 0.000001, index max_iter = 100):eps_x(eps_x), eps_y(eps_y), h(h), max_iter(max_iter) {}
//
//	template <typename func>
//	static matrix jacoby(const func& f, const vec& x, double h) {
//		const index n = x.size();
//
//		matrix J(n, n);
//		for (index i = 0; i < n; i++) {
//			vec xp = x, xn = x;
//			xp[i] += h;
//			xn[i] -= h;
//
//			J.col(i) = (f(xp) - f(xn)) / (2 * h);
//		}
//		return J;
//	}
//
//	static double norm(const vec& m) {
//		double max = 0;
//		for (index i = 0; i < m.size(); ++i) {
//			if (std::abs(m[i]) > max) {
//				max = std::abs(m[i]);
//			}
//		}
//		return max;
//	}
//
//	static bool isfinite(const vec& v) {
//		for (index i = 0; i < v.size(); ++i) {
//			if (!std::isfinite(v[i])) {
//				return false;
//			}
//		}
//		return true;
//	}
//
//	template <typename func>
//	structed_result operator()(const func& f, const vec& x0) const {
//		vec x = x0;
//		vec f_x = f(x);
//
//		if (f_x.size() != x.size()) {
//			return make(RESULT::INCORRECT_INPUT, 0, x, 0);
//		}
//		if (!isfinite(f_x)) {
//			return make(RESULT::NON_FINITE, 0, x, 0);
//		}
//		lup_solver solv;
//		double last_d = 0;
//		for (index iter = 0; iter < max_iter; ++iter) {
//			
//			const double normulus = norm(f_x);
//			if (normulus < eps_y) {
//				return make(RESULT::SUCCESS, iter, x, last_d, normulus);
//			}
//
//			matrix J = jacoby(f, x, h);
//			if (!J.allFinite()) {
//				return make(RESULT::NON_FINITE, iter, x, last_d, normulus);
//			}
//
//			//vec delta = J.partialPivLu().solve(-f_x);   // ВРЕМЕННО LUP
//			auto check = solv.factorize(J);
//			if(check != lup_status::SUCCESS){
//				switch (check) {
//					case lup_status::NON_FINITE: { return make(RESULT::NON_FINITE, iter, x, last_d, normulus) };
//					case lup_status::NOT_SQUARE: { return make(RESULT::INCORRECT_INPUT, iter, x, last_d, normulus) };
//					case lup_status::SINGULAR:{ return make(RESULT::SINGULAR_JACOBIAN, iter, x, last_d, normulus) };
//				}
//			}
//
//			vec delta = solv.solve(-f_x);
//
//			if (!delta.allFinite()) {
//				return make(RESULT::SINGULAR_JACOBIAN, iter, x, last_d, normulus);
//			}
//			last_d = norm(delta);
//
//			vec x_new = x + delta;
//			vec f_new = f(x_new);
//			if (!isfinite(f_new)) {
//				return make(RESULT::NON_FINITE, iter + 1, x_new, last_d);
//			}
//
//			const double r_new = norm(f_new);
//			if (last_d < eps_x) {
//				return make(r_new < eps_y ? RESULT::SUCCESS : RESULT::STAGNATION, iter + 1, x_new, last_d, r_new);
//			}
//
//			x = x_new;
//			f_x = f_new;
//		}
//
//		return make(RESULT::ITER_LIMIT, max_iter, x, last_d, norm(f_x));
//	}
//};