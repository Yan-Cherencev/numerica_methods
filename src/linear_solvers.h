#pragma once

#include <cmath>
#include <iostream>
#include <optional>
#include <vector>
#include <numeric>
#include <utility>
#include <algorithm>

#include <Eigen/Core>
//похуй хуярим всё в .h

using vec = Eigen::VectorXd; 
using matrix = Eigen::MatrixXd;
using index = Eigen::Index;


enum class lup_status{
	SUCCESS,
	NOT_SQUARE,
	NON_FINITE,
	SINGULAR
};

inline std::ostream& operator<<(std::ostream& os, const lup_status& res) {
	switch (res) {
		case lup_status::SUCCESS:           return os << "SUCCESS";
		case lup_status::NOT_SQUARE:        return os << "NOT_SQUARE";
		case lup_status::NON_FINITE:   return os << "NON_FINITE";
		case lup_status::SINGULAR:        return os << "SINGULAR";
		default:                        return os << "UNKNOWN";
	}
}

class lup_solver {

public:
	matrix LU;
	std::vector<index> perm;
	index n = 0;
	double eps_pivot;


	explicit lup_solver(double eps_pivot = 1e-12) : eps_pivot(eps_pivot) {}

	lup_status factorize(const matrix& A) {
		if (A.rows()!=A.cols() || A.rows()==0) {
			n = 0;
			return lup_status::NOT_SQUARE;
		}

		if (!A.allFinite()) {
			n = 0;
			return lup_status::NON_FINITE;
		}

		n = A.rows();

		LU = A; 

		perm.resize(n);
		std::iota(perm.begin(), perm.end(), index{0}); 


		double scale = 0;
		for (index k = 0; k < n; ++k) {
			for (index i = 0; i < n; ++i) {
				scale = std::max(std::abs(A(i, k)), scale);
			}
		}
		double tol = eps_pivot * scale;
		for (index k = 0; k < n;++k) {
			
			double max = std::abs(LU(k, k));
			index max_row = k;
			for(index i = k+1;i<n;++i ){

				if (std::abs(LU(i, k))>max) {
					max = (std::abs(LU(i, k)));
					max_row = i;
				}
			}

			if (!std::isfinite(max)) { 
				n = 0; 
				return lup_status::NON_FINITE; 
			}
			if (max <= tol){ 
				n = 0; 
				return lup_status::SINGULAR; 
			}

			if (max_row != k) {
				LU.row(k).swap(LU.row(max_row));
				std::swap(perm[k], perm[max_row]);
			}


			for (index i = k + 1; i < n; ++i) {
				LU(i, k) = LU(i, k) / LU(k, k);
				for (index j = k + 1; j < n; ++j) {
					LU(i, j) = LU(i, j) - LU(i, k) * LU(k, j);
				}
			}
		}

		return lup_status::SUCCESS;
	}
	vec solve(const vec& b) const { 
		if (b.size() != n || n==0) {
			return vec();
		}
		// L * y = P *b
		// U * x = y
		vec y(n);
		for (index i = 0; i < n; ++i) {
			y(i) = b(perm[i]);
		}

		for (index i = 0; i < n;++i) {
			for (index j = 0; j < i; ++j) {
				y(i) -= LU(i, j) * y(j);
			}
		}

		vec x(n);
		for (index i = n-1; i > -1;--i) {
			double sum = y(i);
			for (index j = i+1; j < n; ++j) {
				sum -= LU(i,j)*x(j);
			}
			x(i) = sum/ LU(i,i);
		}


		return x;
	}
};