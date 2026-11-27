#include "bitsection.h"

std::ostream& operator<<(std::ostream& os, const RESULT& res) {
	switch (res) {
		case RESULT::SUCCESS:        return os << "SUCCESS";
		case RESULT::NO_SIGN_CHANGE:        return os << "NO_SIGN_CHANGE";
		case RESULT::ITER_LIMIT: return os << "ITER_LIMIT";
		case RESULT::INCORRECT_INPUT: return os << "INCORRECT_INPUT";
        case RESULT::INIT_APROX_NOT_FOUND: return os << "INIT_APROX_NOT_FOUND";
        case RESULT::BAD_DERIVATIVE: return os << "BAD_DERIVATIVE";
        case RESULT::STAGNATION:     return os << "STAGNATION";
        case RESULT::OUT_OF_INTERVAL:     return os << "OUT_OF_INTERVAL";
        case RESULT::ERROR:          return os << "ERROR";
	default:                     return os << "UNKNOWN";
	}
}

std::ostream& operator<<(std::ostream& os, const METHOD_TYPE& res){
    switch (res) {
		case METHOD_TYPE::BISECTION:        return os << "BISECTION";
		case METHOD_TYPE::NEWTON:        return os << "NEWTON";
	default:                     return os << "UNKNOWN";
	}
}

std::ostream& operator<<(std::ostream& out, const structed_result& data){
	out<<"Result: " << data.res << "\n" << "Iterations: " << data.iter_count << "\n";
	out << "Discrepancy: ";
    if (data.discrepancy.has_value()) {
        out << data.discrepancy.value();
    }
	else {
        out << "N/A";
    }
    out << "\n";

    out << "Roots: ";
    if (data.root.has_value()) {
        out << data.root.value();
    } else {
        out << "N/A";
    }
	return out;
}
//first>second - true
bool comp(const scan_result& first, const scan_result& second){
    if (first.res.res == RESULT::SUCCESS && second.res.res == RESULT::SUCCESS) {
        return first.res.root > second.res.root;
    }
    else if (first.res.res == RESULT::SUCCESS) {
        return true;
    }
    else if (second.res.res == RESULT::SUCCESS) {
        return false;
    }
    else{
        return false;
    }
}

newton::newton(double eps_x,double eps_y, size_t max_iteration, double small_increment){
    this->eps_x = eps_x;
    this->eps_y = eps_y;
    this->max_iterations = max_iteration;
    h = small_increment;
}


