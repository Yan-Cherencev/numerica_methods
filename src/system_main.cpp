#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "linear_solvers.h"
#include "newton_system.h"

struct slae {
	std::string name;
	matrix A;
	vec b;
	bool has_exact = false;
	vec exact;
};

struct sys1 {
	std::string name;
	double a = 0, b = 0, R = 1, c = 0, d = 0;
	std::vector<vec> starts;
};

struct sys23 {
	std::string name;
	double a = 0, b = 0, c = 0, d = 0;
	std::vector<vec> starts;
};

struct nd {
	std::string name;
	std::vector<vec> starts;
};

bool next_line(std::ifstream& fin, std::istringstream& iss) {
	std::string line;
	while (std::getline(fin, line)) {
		std::size_t comment_pos = line.find('#');
		if (comment_pos != std::string::npos) {
			line.erase(comment_pos);
		}
		if (line.find_first_not_of(" \t\r\n") == std::string::npos) {
			continue;
		}
		iss.str(line);
		iss.clear();
		return true;
	}
	return false;
}

int main(int argc, char* argv[]) {
	const std::string filename = (argc > 1) ? argv[1] : "matrix_in.txt";
	std::ifstream fin(filename);
	if (!fin.is_open()) {
		std::cerr << "Error: cannot open config file: " << filename << "\n";
		return 1;
	}

	double eps_pivot = 1e-12;
	double eps_x = 1e-6;
	double eps_y = 1e-6;
	double diff_h = 1e-6;
	index max_iter = 100;

	std::vector<slae> slae_tests;
	std::vector<sys1> sys1_tests;
	std::vector<sys23> sys2_tests;
	std::vector<sys23> sys3_tests;
	std::vector<nd> sys3d_tests;
	std::vector<nd> sys_nd_tests;
	std::vector<vec> nonfinite_starts;

	std::istringstream iss;
	while (next_line(fin, iss)) {
		std::string key;
		iss >> key;

		if (key == "eps_pivot") {
			if (!(iss >> eps_pivot)) return 1;
		} else if (key == "eps_x") {
			if (!(iss >> eps_x)) return 1;
		} else if (key == "eps_y") {
			if (!(iss >> eps_y)) return 1;
		} else if (key == "diff_h") {
			if (!(iss >> diff_h)) return 1;
		} else if (key == "max_iter") {
			if (!(iss >> max_iter)) return 1;
		} else if (key == "slae_test") {
			slae item;
			index size = 0;
			int has_exact_flag = 0;
			if (!(iss >> item.name >> size >> has_exact_flag) || size <= 0) {
				std::cerr << "Invalid slae_test header\n";
				return 1;
			}
			item.A.resize(size, size);
			item.b.resize(size);
			item.has_exact = (has_exact_flag != 0);

			for (index r = 0; r < size; ++r) {
				if (!next_line(fin, iss)) return 1;

				for (index c = 0; c < size; ++c) {
					if (!(iss >> item.A(r, c))) return 1;
				}
			}
			if (!next_line(fin, iss)) return 1;
			for (index i = 0; i < size; ++i) {
				if (!(iss >> item.b(i))) return 1;
			}
			if (item.has_exact) {
				item.exact.resize(size);
				if (!next_line(fin, iss)) return 1;

				for (index i = 0; i < size; ++i) {
					if (!(iss >> item.exact(i))) return 1;
				}
			}
			slae_tests.push_back(item);
		} else if (key == "sys1_case") {
			sys1 item;
			int count = 0;
			if (!(iss >> item.name >> item.a >> item.b >> item.R >> item.c >> item.d >> count) || count < 0) {
				std::cerr << "Invalid sys1_case header\n";
				return 1;
			}
			for (int k = 0; k < count; ++k) {
				if (!next_line(fin, iss)) return 1;
				vec x0(2);
				if (!(iss >> x0(0) >> x0(1))) return 1;
				item.starts.push_back(x0);
			}
			sys1_tests.push_back(item);
		} else if (key == "sys2_case" || key == "sys3_case") {
			sys23 item;
			int count = 0;
			if (!(iss >> item.name >> item.a >> item.b >> item.c >> item.d >> count) || count < 0) {
				std::cerr << "Invalid " << key << " header\n";
				return 1;
			}
			for (int k = 0; k < count; ++k) {
				if (!next_line(fin, iss)) return 1;
				vec x0(2);
				if (!(iss >> x0(0) >> x0(1))) return 1;
				item.starts.push_back(x0);
			}
			if (key == "sys2_case") sys2_tests.push_back(item);
			else sys3_tests.push_back(item);
		} else if (key == "sys3d_case") {
			nd item;
			int count = 0;
			if (!(iss >> item.name >> count) || count < 0) {
				std::cerr << "Invalid sys3d_case header\n";
				return 1;
			}
			for (int k = 0; k < count; ++k) {
				if (!next_line(fin, iss)) return 1;
				vec x0(3);
				if (!(iss >> x0(0) >> x0(1) >> x0(2))) return 1;
				item.starts.push_back(x0);
			}
			sys3d_tests.push_back(item);
		} else if (key == "sys_nd_case") {
			nd item;
			index dim = 0;
			int count = 0;
			if (!(iss >> item.name >> dim >> count) || dim <= 0 || count < 0) {
				std::cerr << "Invalid sys_nd_case header\n";
				return 1;
			}
			for (int k = 0; k < count; ++k) {
				if (!next_line(fin, iss)) return 1;
				vec x0(dim);
				for (index i = 0; i < dim; ++i) {
					if (!(iss >> x0(i))) return 1;
				}
				item.starts.push_back(x0);
			}
			sys_nd_tests.push_back(item);
		} else if (key == "nonfinite_start") {
			vec x0(2);
			if (!(iss >> x0(0) >> x0(1))) return 1;
			nonfinite_starts.push_back(x0);
		} else {
			std::cerr << "Unknown config key: " << key << "\n";
			return 1;
		}
	}

	// =========================================================
	// 1. Тесты LUP
	// =========================================================
	std::cout << "=== 1. LUP tests (eps_pivot = " << eps_pivot << ") ===\n";
	lup_solver solver(eps_pivot);
	for (const slae& test : slae_tests) {
		lup_status st = solver.factorize(test.A);
		std::cout << test.name << " -> status: " << static_cast<int>(st);
		if (st == lup_status::SUCCESS) {
			vec x = solver.solve(test.b);
			double residual = (test.A * x - test.b).cwiseAbs().maxCoeff();
			std::cout << ", x = (" << x.transpose() << "), ||Ax-b|| = " << residual;
			if (test.has_exact) {
				double error = (x - test.exact).cwiseAbs().maxCoeff();
				std::cout << ", ||x-x*|| = " << error;
			}
		}
		std::cout << "\n";
	}
	std::cout << "\n";

	// =========================================================
	// 2. Метод Ньютона с параметрами из файла
	// =========================================================
	newton_matrix nm(eps_x, eps_y, diff_h, max_iter,eps_pivot);
	std::cout << "Newton config: eps_x = " << eps_x << ", eps_y = " << eps_y
	          << ", h = " << diff_h << ", max_iter = " << max_iter << "\n\n";

	std::cout << "=== 2. System 1 ===\n";
	for (const sys1& item : sys1_tests) {
		std::cout << "[" << item.name << "] a=" << item.a << " b=" << item.b
		          << " R=" << item.R << " c=" << item.c << " d=" << item.d << "\n";
		auto sys1 = [&](const vec& v) -> vec {
			vec r(2);
			r(0) = (v(0) - item.a) * (v(0) - item.a) + (v(1) - item.b) * (v(1) - item.b) - item.R * item.R;
			r(1) = (v(0) - item.c) - (v(1) - item.d);
			return r;
		};
		for (const vec& x0 : item.starts) {
			auto res = nm(sys1, x0);
			std::cout << "  x0 = (" << x0.transpose() << ") -> " << res.res
			          << ", iters = " << res.iter_count << ", dx = " << res.last_delta;
			if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
			if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
			std::cout << "\n";
		}
	}
	std::cout << "\n";

	std::cout << "=== 3. System 2 ===\n";
	for (const sys23& item : sys2_tests) {
		std::cout << "[" << item.name << "] a=" << item.a << " b=" << item.b
		          << " c=" << item.c << " d=" << item.d << "\n";
		auto sys2 = [&](const vec& v) -> vec {
			vec r(2);
			r(0) = (v(0) - item.a) * (v(0) - item.a) + (v(1) - item.b) - 1.0;
			r(1) = (v(0) - item.c) + (v(1) - item.d) * (v(1) - item.d) - 1.0;
			return r;
		};
		for (const vec& x0 : item.starts) {
			auto res = nm(sys2, x0);
			std::cout << "  x0 = (" << x0.transpose() << ") -> " << res.res
			          << ", iters = " << res.iter_count;
			if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
			if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
			std::cout << "\n";
		}
	}
	std::cout << "\n";

	std::cout << "=== 4. System 3 ===\n";
	for (const sys23& item : sys3_tests) {
		std::cout << "[" << item.name << "] a=" << item.a << " b=" << item.b
		          << " c=" << item.c << " d=" << item.d << "\n";
		auto sys3 = [&](const vec& v) -> vec {
			vec r(2);
			r(0) = (v(0) - item.a) * (v(0) - item.a) - (v(1) - item.b);
			r(1) = (v(1) - item.d) * (v(1) - item.d) - (v(0) - item.c);
			return r;
		};
		for (const vec& x0 : item.starts) {
			auto res = nm(sys3, x0);
			std::cout << "  x0 = (" << x0.transpose() << ") -> " << res.res
			          << ", iters = " << res.iter_count;
			if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
			if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
			std::cout << "\n";
		}
	}
	std::cout << "\n";

	std::cout << "=== 5. Systems n > 2 ===\n";
	auto sys3d = [](const vec& v) -> vec {
		vec r(3);
		r(0) = v(0) * v(0) + v(1) * v(1) + v(2) * v(2) - 3.0;
		r(1) = v(0) + v(1) - v(2) - 1.0;
		r(2) = v(0) * v(0) - v(1) + v(2) - 1.0;
		return r;
	};
	for (const nd& item : sys3d_tests) {
		std::cout << "[" << item.name << "]\n";
		for (const vec& x0 : item.starts) {
			auto res = nm(sys3d, x0);
			std::cout << "  x0 = (" << x0.transpose() << ") -> " << res.res
			          << ", iters = " << res.iter_count;
			if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
			if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
			std::cout << "\n";
		}
	}

	auto sys_nd = [](const vec& v) -> vec {
		const index n = v.size();
		vec r(n);
		for (index i = 0; i < n; ++i) {
			r(i) = v(i) * v(i) + 0.5 * v((i + 1) % n) - 1.5;
		}
		return r;
	};
	for (const nd& item : sys_nd_tests) {
		std::cout << "[" << item.name << "]\n";
		for (const vec& x0 : item.starts) {
			auto res = nm(sys_nd, x0);
			std::cout << "  x0 = (" << x0.transpose() << ") -> " << res.res
			          << ", iters = " << res.iter_count;
			if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
			if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
			std::cout << "\n";
		}
	}
	std::cout << "\n";

	if (!nonfinite_starts.empty()) {
		std::cout << "=== 6. Non-finite check ===\n";
		auto sys_log = [](const vec& v) -> vec {
			vec r(2);
			r(0) = std::log(v(0));
			r(1) = v(1) - 1.0;
			return r;
		};
		for (const vec& x0 : nonfinite_starts) {
			auto res = nm(sys_log, x0);
			std::cout << "  log x0 = (" << x0.transpose() << ") -> " << res.res << "\n";
		}
	}
	system("pause");
	return 0;
}
























































//#include <cmath>
//#include <iostream>
//#include <vector>
//
//#include "linear_solvers.h"
//#include "newton_system.h"
//
//int main() {
//
//
//	// =========================================================
//	// 1. Проверка линейного решателя (LUP) по ТЗ
//	// =========================================================
//	std::cout << "=== 1. LUP tests ===\n";
//	lup_solver solver;
//
//	// Обязательная система 4x4
//	matrix A1(4, 4);
//	A1 <<  8, -1,  1,  0,
//	      -1,  7, -1,  1,
//	       1, -1,  6, -1,
//	       0,  1, -1,  5;
//
//	vec b1(4);
//	b1 << 11, -13, 6, 12;
//
//	vec x1_exact(4);
//	x1_exact << 1, -2, 1, 3;
//
//	if (solver.factorize(A1) == lup_status::SUCCESS) {
//		vec x1 = solver.solve(b1);
//		double residual = (A1 * x1 - b1).cwiseAbs().maxCoeff();
//		double error = (x1 - x1_exact).cwiseAbs().maxCoeff();
//		std::cout << "4x4: x = (" << x1.transpose() << ")"
//		          << ", ||Ax-b|| = " << residual
//		          << ", ||x-x*|| = " << error << "\n";
//	}
//
//	// Дополнительная система 3x3 с нулём на диагонали
//	matrix A2(3, 3);
//	A2 << 0, 2, 1,
//	      1, 1, 0,
//	      2, 0, 1;
//
//	vec b2(3);
//	b2 << 3, 3, 1;
//
//	if (solver.factorize(A2) == lup_status::SUCCESS) {
//		vec x2 = solver.solve(b2);
//		double residual = (A2 * x2 - b2).cwiseAbs().maxCoeff();
//		std::cout << "3x3: x = (" << x2.transpose() << ")"
//		          << ", ||Ax-b|| = " << residual << "\n";
//	}
//
//	// Вырожденная матрица
//	matrix A_sing(3, 3);
//	A_sing << 1, 2, 3,
//	          0, 1, 2,
//	          1, 3, 5;
//	std::cout << "Singular status: " << static_cast<int>(solver.factorize(A_sing)) << " (3 = SINGULAR)\n\n";
//
//	// =========================================================
//	// 2. Метод Ньютона: системы из ТЗ
//	// =========================================================
//	newton_matrix nm(1e-6, 1e-6, 1e-6, 100);
//
//	// --- Система 1: (x - a)^2 + (y - b)^2 - R^2 = 0, (x - c) - (y - d) = 0 ---
//	std::cout << "=== 2. System 1 ===\n";
//	double a = 0, b = 0, R = 2, c = 1, d = 1;
//	auto sys1 = [&](const vec& v) -> vec {
//		vec r(2);
//		r(0) = (v(0) - a) * (v(0) - a) + (v(1) - b) * (v(1) - b) - R * R;
//		r(1) = (v(0) - c) - (v(1) - d);
//		return r;
//	};
//
//	// 10 начальных приближений (8 сходятся к разным корням, 2 падают с вырожденным якобианом)
//	std::vector<vec> starts1 = {
//		(vec(2) <<  3.0,  1.0).finished(),
//		(vec(2) <<  2.0,  2.0).finished(),
//		(vec(2) <<  5.0,  0.0).finished(),
//		(vec(2) <<  0.5,  0.5).finished(),
//		(vec(2) << -3.0, -1.0).finished(),
//		(vec(2) << -2.0, -2.0).finished(),
//		(vec(2) << -5.0,  0.0).finished(),
//		(vec(2) << -0.5, -0.5).finished(),
//		(vec(2) <<  0.0,  0.0).finished(), // det(J) = 0
//		(vec(2) <<  1.0, -1.0).finished()  // det(J) = 0
//	};
//
//	for (const vec& x0 : starts1) {
//		auto res = nm(sys1, x0);
//		std::cout << "x0 = (" << x0.transpose() << ") -> " << res.res
//		          << ", iters = " << res.iter_count
//		          << ", dx = " << res.last_delta;
//		if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
//		if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
//		std::cout << "\n";
//	}
//
//	// Другие параметры для Системы 1 (прямая не пересекает окружность -> корней нет)
//	a = 0; b = 0; R = 1; c = 0; d = 5;
//	auto res_no_root = nm(sys1, (vec(2) << 0.0, 2.0).finished());
//	std::cout << "No roots (R=1, d=5): " << res_no_root.res
//	          << ", iters = " << res_no_root.iter_count
//	          << ", F = " << *res_no_root.discrepancy << "\n\n";
//
//	// --- Система 2: (x - a)^2 + (y - b) - 1 = 0, (x - c) + (y - d)^2 - 1 = 0 ---
//	std::cout << "=== 3. System 2 ===\n";
//	a = 0; b = 0; c = 0; d = 0;
//	auto sys2 = [&](const vec& v) -> vec {
//		vec r(2);
//		r(0) = (v(0) - a) * (v(0) - a) + (v(1) - b) - 1.0;
//		r(1) = (v(0) - c) + (v(1) - d) * (v(1) - d) - 1.0;
//		return r;
//	};
//
//	std::vector<vec> starts2 = {
//		(vec(2) <<  0.2,  1.2).finished(),
//		(vec(2) <<  1.2,  0.2).finished(),
//		(vec(2) <<  0.7,  0.7).finished(),
//		(vec(2) << -2.0, -2.0).finished(),
//		(vec(2) << -1.0,  2.0).finished(),
//		(vec(2) <<  2.0, -1.0).finished(),
//		(vec(2) <<  0.0,  0.0).finished(),
//		(vec(2) << -0.5, -0.5).finished() // вырожденный якобиан
//	};
//
//	for (const vec& x0 : starts2) {
//		auto res = nm(sys2, x0);
//		std::cout << "x0 = (" << x0.transpose() << ") -> " << res.res
//		          << ", iters = " << res.iter_count;
//		if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
//		if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
//		std::cout << "\n";
//	}
//
//	// Меняем параметры Системы 2
//	a = 1; b = 1; c = 1; d = 1;
//	auto res_s2_shift = nm(sys2, (vec(2) << 2.2, 1.2).finished());
//	std::cout << "Shifted (1,1): " << res_s2_shift.res
//	          << ", x = (" << res_s2_shift.decision->transpose() << ")\n\n";
//
//	// --- Система 3: (x - a)^2 - (y - b) = 0, (y - d)^2 - (x - c) = 0 ---
//	std::cout << "=== 4. System 3 ===\n";
//	a = 0; b = 0; c = 0; d = 0;
//	auto sys3 = [&](const vec& v) -> vec {
//		vec r(2);
//		r(0) = (v(0) - a) * (v(0) - a) - (v(1) - b);
//		r(1) = (v(1) - d) * (v(1) - d) - (v(0) - c);
//		return r;
//	};
//
//	std::vector<vec> starts3 = {
//		(vec(2) <<  0.1,  0.1).finished(),
//		(vec(2) << -0.5,  0.5).finished(),
//		(vec(2) <<  2.0,  2.0).finished(),
//		(vec(2) <<  1.5,  0.8).finished(),
//		(vec(2) <<  0.8,  1.5).finished(),
//		(vec(2) << -2.0, -2.0).finished(),
//		(vec(2) <<  3.0, -1.0).finished(),
//		(vec(2) <<  0.5,  0.5).finished()
//	};
//
//	for (const vec& x0 : starts3) {
//		auto res = nm(sys3, x0);
//		std::cout << "x0 = (" << x0.transpose() << ") -> " << res.res
//		          << ", iters = " << res.iter_count;
//		if (res.discrepancy) std::cout << ", F = " << *res.discrepancy;
//		if (res.decision)    std::cout << ", x = (" << res.decision->transpose() << ")";
//		std::cout << "\n";
//	}
//
//	// Меняем параметры Системы 3
//	a = 1; b = 2; c = 1; d = 2;
//	auto res_s3_shift = nm(sys3, (vec(2) << 2.5, 3.5).finished());
//	std::cout << "Shifted (1,2): " << res_s3_shift.res
//	          << ", x = (" << res_s3_shift.decision->transpose() << ")\n\n";
//
//	// =========================================================
//	// 3. Системы размерности n > 2
//	// =========================================================
//	std::cout << "=== 5. Systems n > 2 ===\n";
//
//	// Пример n = 3 (корень (1, 1, 1))
//	auto sys3d = [](const vec& v) -> vec {
//		vec r(3);
//		r(0) = v(0) * v(0) + v(1) * v(1) + v(2) * v(2) - 3.0;
//		r(1) = v(0) + v(1) - v(2) - 1.0;
//		r(2) = v(0) * v(0) - v(1) + v(2) - 1.0;
//		return r;
//	};
//	auto res_3d_ok = nm(sys3d, (vec(3) << 2.0, 0.5, 2.0).finished());
//	auto res_3d_fail = nm(sys3d, (vec(3) << -2.0, 2.0, 1.0).finished());
//	std::cout << "3D ok:   " << res_3d_ok.res << ", iters = " << res_3d_ok.iter_count
//	          << ", x = (" << res_3d_ok.decision->transpose() << ")\n";
//	std::cout << "3D fail: " << res_3d_fail.res << ", iters = " << res_3d_fail.iter_count
//	          << ", F = " << *res_3d_fail.discrepancy << "\n";
//
//	// Пример для произвольного n = 4 (корень (1, 1, 1, 1))
//	auto sys_nd = [](const vec& v) -> vec {
//		const index n = v.size();
//		vec r(n);
//		for (index i = 0; i < n; ++i) {
//			r(i) = v(i) * v(i) + 0.5 * v((i + 1) % n) - 1.5;
//		}
//		return r;
//	};
//	auto res_4d = nm(sys_nd, vec::Constant(4, 2.0));
//	std::cout << "4D:      " << res_4d.res << ", iters = " << res_4d.iter_count
//	          << ", x = (" << res_4d.decision->transpose() << ")\n";
//
//	auto res_5d = nm(sys_nd, vec::Constant(5, 2.0));
//	std::cout << "5D:      " << res_5d.res << ", iters = " << res_5d.iter_count
//	          << ", x = (" << res_5d.decision->transpose() << ")\n\n";
//
//	// =========================================================
//	// 4. Проверка нечисловых значений
//	// =========================================================
//	std::cout << "=== 6. Non-finite check ===\n";
//	auto sys_log = [](const vec& v) -> vec {
//		vec r(2);
//		r(0) = std::log(v(0));
//		r(1) = v(1) - 1.0;
//		return r;
//	};
//	auto res_nan = nm(sys_log, (vec(2) << -1.0, 0.0).finished());
//	std::cout << "log(-1): " << res_nan.res << "\n";
//
//	return 0;
//}