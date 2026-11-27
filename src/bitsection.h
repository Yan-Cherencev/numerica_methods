#pragma once
#include <algorithm>
#include <optional>
#include <iostream>
#include <fstream>
#include <utility>
#include <ostream>
#include <cstddef>
#include <vector>
#include <cmath>



enum class RESULT {
	SUCCESS,
	NO_SIGN_CHANGE,
	ITER_LIMIT,
	INCORRECT_INPUT,
	INIT_APROX_NOT_FOUND,
	BAD_DERIVATIVE,
	STAGNATION,
	OUT_OF_INTERVAL,
	ERROR
	// ещё чё-то добавим
};

enum class METHOD_TYPE {
	BISECTION,
	NEWTON
};

std::ostream& operator<<(std::ostream& os, const RESULT& res);
std::ostream& operator<<(std::ostream& os, const METHOD_TYPE& res);

struct structed_result {
	RESULT res;
	size_t iter_count = 0;
	std::optional<double> discrepancy;
	std::optional<double> root;
};

//template<typename T>
struct scan_result {
	double mu;
	METHOD_TYPE type;
	structed_result res;

	double x0;
	std::pair<double, double> interval;
	//T parameter;
};

std::ostream& operator<<(std::ostream& out, const structed_result& data);

int inline sgn(double x,double eps) {
		if (std::abs(x) < eps) {
			return 0;
		}
		if (x > 0) {
			return 1;
		}
		else {
			return -1;
		}
	}

template<typename T>
double df_dx(const T &f, double x, double h){
    return (f(x+h) - f(x-h))/(2*h);
}

bool comp(const scan_result &first, const scan_result &second);

class method {
protected:
	double eps_x;
	double eps_y;
	size_t max_iterations; 
public:
	method(double eps_x = 0.00001, double eps_y = 0.00001, size_t max_iterations = 100):eps_x(eps_x),eps_y(eps_y) ,max_iterations(max_iterations)  {};
	void set_precision(double  ep_x,double  ep_y) { eps_x = ep_x;eps_y = ep_y; };
	void set_max_iteration(size_t max_iter) { max_iterations = max_iter; };

	bool litx(double x) const {
		return std::abs(x) < eps_x;
	}
	bool lity(double y) const {
		return std::abs(y) < eps_y;
	}

	double get_eps_x() const {
		return eps_x;
	}

	int inline sgny(double x) {
		return sgn(x, eps_y);
	}
};


class bisection: public method {
public:
	bisection(double eps_x = 0.00001,double eps_y = 0.00001, size_t max_iterations = 100) :method(eps_x,eps_y,max_iterations) {};

	template<typename T>
	structed_result operator() (const T &f, double a, double b) const {
		if (b < a) {
			std::swap(a, b);
		}
		if (a == b) {
			return { RESULT::INCORRECT_INPUT };
		}
		auto fa = f(a);
		auto fb = f(b);

		if(!isfinite(fa) || !isfinite(fb)) {
			return { RESULT::ERROR };
		}

		if (std::abs(fa) < eps_y) {
			return { RESULT::SUCCESS, 0, std::abs(fa), a };
		}
		if (std::abs(fb) < eps_y) {
			return { RESULT::SUCCESS, 0,  std::abs(fb), b };
		}

		if (sgn(fa,eps_y) == sgn(fb,eps_y)) {
			return { RESULT::NO_SIGN_CHANGE };
		}

		size_t iter = 0;
		double bk = b, ak = a;
		double xk = ak + (bk-ak)/2;
		while (std::abs(bk - ak) > eps_x) {

			++iter;
			if(iter>max_iterations){
				return { RESULT::ITER_LIMIT,max_iterations};
			}

			xk = ak + (bk-ak)/2;
			auto fxk = f(xk);
			if(!isfinite(fxk)){
				return { RESULT::ERROR,iter};
			}	
			if (std::abs(fxk) < eps_y) {
					return { RESULT::SUCCESS, iter, std::abs(fxk), xk };
			}
			if (sgn(f(ak),eps_y) != sgn(fxk,eps_y)) {
				bk = xk;
			}	
			else{
				ak = xk;
			}
		}

		xk = (bk + ak) / 2;
		auto mod_f_x = std::abs(f(xk));
		//if(mod_f_x < eps_y){
			return{ RESULT::SUCCESS, iter, mod_f_x, xk };
		//}
		/*else {
			return { RESULT::ERROR, iter,mod_f_x,xk };
		}*/
	}
}; 

class newton:public method {
	double h;
public:
	newton(double eps_x = 0.00001, double eps_y = 0.00001, size_t max_iteration = 100, double small_increment = 0.000001);

	//вполне вероятно есть более эффективный способ искать стартовую аппроксимацию, типа бисекеции или просто прыгать на другое расстояние
	//template<typename T>
	//structed_result find_start_aprox(const T& f, double a, double b)  const {
	//	//if(std::abs(df_dx(f, x0, h)) < eps){
	//	size_t iter = 0;
	//	double x0 = a;
	//	while (std::abs(df_dx(f, x0, h)) < eps_x) {
	//		x0 += step;
	//		++iter;
	//		if (x0 > b) {
	//			return{ RESULT::INIT_APROX_NOT_FOUND };
	//		}
	//	}
	//	return { RESULT::SUCCESS,iter,std::nullopt,x0};
	//}

	template<typename T>
	structed_result operator() (const T& f, double x0) const {
		/*if (b < a) {
			std::swap(a, b);
		}
		if (a == b) {
			return { RESULT::INCORRECT_INPUT };
		}*/

		if (auto temp = std::abs(f(x0)); temp < eps_y) {
			return { RESULT::SUCCESS, 0,temp, x0 };
		}

		//auto fa = f(a);
		//auto fb = f(b);
		double xn = x0;
		size_t iter = 0;

		while (true) {
			if (iter >= max_iterations) {
				return { RESULT::ITER_LIMIT, iter };
			}
			++iter;

			auto df_xn = df_dx(f, xn, h);
			if (!std::isfinite(df_xn) || lity(df_xn)) {
				return { RESULT::BAD_DERIVATIVE,iter };
			}

			double xn_next = xn - f(xn) / df_xn;
			if (!std::isfinite(xn_next)) {
				return { RESULT::ERROR, iter };
			}

			auto f_xn_next = std::abs(f(xn_next));
			if (!std::isfinite(f_xn_next)) {
				return { RESULT::ERROR, iter };
			}

			if (std::abs(xn - xn_next) < eps_x) {
				if(f_xn_next < eps_y){
					return { RESULT::SUCCESS, iter,std::abs(f_xn_next), xn_next };
				}
				else {
					return{ RESULT::STAGNATION, iter, std::abs(f_xn_next), xn_next };
				}
			}
			xn = xn_next;
		}

		return { RESULT::ITER_LIMIT,iter };
	}
}; 

class root_scaner {
	bisection bis;
	newton newt;

public:
	root_scaner(bisection bis, newton newt) : bis(bis), newt(newt) {};

	//возможно unorderet_set будет пизже, ибо так можно сразу от дубликатов избавиться
	template<typename T>
	std::vector<scan_result> scan_bisection(const T &f,double mu, double a, double b, double grid_step) {
		//ещё хочется чуть-чуть выебнутся, когда мы нашли уже подходящею пару точек, между которыми функция меняет знак, то можно в отдельный поток запускать бисекцию на этом отрезке
		
		if (grid_step <= 0) {
			return {};
		}

		std::vector<scan_result> result;
		double l = a;
		double fl = f(l);
		for (double r = std::min(l + grid_step, b); ; r = std::min(r + grid_step, b)) {

			double fr = f(r);

			if ((fl < 0 && fr > 0) || (fl > 0 && fr < 0) || bis.lity(fl) || bis.lity(fr)) {
				result.push_back({ mu, METHOD_TYPE::BISECTION, bis(f, l, r), 0.0, {l, r}});
			}

			if (r >= b) { break; }

			l = r;
			fl = fr;
		}
		return result;
	}
	template<typename T>
	std::vector<scan_result> scan_newton(const T &f,double mu, double a, double b, double grid_step) {

		if (a > b) {
			std::swap(a, b);
		}
		std::vector<scan_result> result;
		double x0 = a;

		while (true) {

			auto temp = newt(f, x0);
			if (temp.root.has_value() && (temp.root.value() < a - newt.get_eps_x() || temp.root.value() > b + newt.get_eps_x())) {
				temp.res = RESULT::OUT_OF_INTERVAL;	
			}
			result.push_back({ mu,METHOD_TYPE::NEWTON,temp,x0,{} });
			if (x0 >= b) {
				break;
			}

			x0 += grid_step;
			x0 = std::min(x0, b);
		}
		return result;
	}

	std::vector<double> merge_root(const std::vector<scan_result> &roots) {
		std::vector<double> uniq_roots;

		if (roots.empty()) {
			return uniq_roots;
		}


		switch(roots[0].type){
		case METHOD_TYPE::BISECTION: {
			size_t ptr = 0;

			while (roots[ptr].res.res!=RESULT::SUCCESS) {
				++ptr;
				if (ptr >= roots.size()) {
					return uniq_roots;
				}
			}

			uniq_roots.push_back(roots[ptr].res.root.value());

			for (size_t i = ptr+1; i < roots.size(); ++i) {

				if (roots[i].res.res == RESULT::SUCCESS) {
					double xi = roots[i].res.root.value();
					double xptr = roots[ptr].res.root.value();

					if (bis.litx(std::abs((xi - xptr)/3))) {
						continue;
					}
					ptr = i;
					uniq_roots.push_back(roots[i].res.root.value());
				}
			}
		} break;
		case METHOD_TYPE::NEWTON: {
			auto sorterd_copy{ roots };
			
			std::sort(sorterd_copy.begin(), sorterd_copy.end(), comp);
			size_t ptr = 0;

			while (sorterd_copy[ptr].res.res!=RESULT::SUCCESS) {
				++ptr;
				if (ptr >= sorterd_copy.size()) {
					return uniq_roots;
				}
			}

			uniq_roots.push_back(sorterd_copy[ptr].res.root.value());

			for (size_t i = ptr+1; i < sorterd_copy.size(); ++i) {
				if (sorterd_copy[i].res.res == RESULT::SUCCESS) {
					double xi = sorterd_copy[i].res.root.value();
					double xptr = sorterd_copy[ptr].res.root.value();

					if (bis.litx(std::abs((xi - xptr)/3))) {
						continue;
					}
					ptr = i;
					uniq_roots.push_back(sorterd_copy[i].res.root.value());
				}
			}

		} break;
		}
		return uniq_roots;
	}
};

