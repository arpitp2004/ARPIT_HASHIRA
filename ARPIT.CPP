#include <iostream>
#include <fstream>
#include <string>
#include <vector>
#include <algorithm>
#include <cctype>

// Usage: ./main <input_json_file>

struct Root {
    long long x;
    long long y;
};

long long base_to_decimal(const std::string& v, int base) {
    long long res = 0;
    for (char ch : v) {
        int d = 0;
        if (ch >= '0' && ch <= '9') d = ch - '0';
        else if (ch >= 'a' && ch <= 'z') d = 10 + (ch - 'a');
        else if (ch >= 'A' && ch <= 'Z') d = 10 + (ch - 'A');
        else continue;
        res = res * base + d;
    }
    return res;
}

// Robust integer extraction from a line like: "k": 3,
int extract_int(const std::string& line) {
    auto pos = line.find(":");
    if (pos == std::string::npos) return -1;
    std::string numstr = line.substr(pos + 1);
    numstr.erase(std::remove_if(numstr.begin(), numstr.end(), [](char ch){
        return !(ch >= '0' && ch <= '9');
    }), numstr.end());
    if (numstr.empty()) return -1;
    return std::stoi(numstr);
}

// Parse roots: extract x (from key order) and y (value, possibly BSON)
std::vector<Root> parse_roots(const std::string& filename) {
    std::ifstream fin(filename);
    if (!fin.is_open()) {
        std::cerr << "Error: Cannot open file " << filename << std::endl;
        return {};
    }
    std::string line;
    int k = 0;
    std::vector<Root> roots;
    int root_idx = 0;
    while (getline(fin, line)) {
        if (line.find("\"k\"") != std::string::npos)
            k = extract_int(line);
        if (line.find("\"base\"") != std::string::npos) {
            int base = extract_int(line);
            getline(fin, line); // value or BSON line
            long long y = 0;
            if (line.find("\"value\"") != std::string::npos) {
                std::string v = line.substr(line.find(":")+2);
                v = v.substr(0, v.find("\"", 1));
                y = base_to_decimal(v, base);
            } else if (line.find("\"$binary\"") != std::string::npos) {
                std::string v = line.substr(line.find(":")+2);
                v = v.substr(0, v.find("\"", 1));
                y = std::stoll(v); // treat BSON as base-10
            }
            roots.push_back({root_idx+1, y});
            root_idx++;
            if (root_idx >= k) break;
        }
    }
    return roots;
}

// Lagrange interpolation at x=0
long long lagrange_at_zero(const std::vector<Root>& roots) {
    int k = roots.size();
    long double result = 0;
    for (int i = 0; i < k; ++i) {
        long double coeff = 1.0;
        for (int j = 0; j < k; ++j) {
            if (j == i) continue;
            coeff *= (0 - roots[j].x) / (double)(roots[i].x - roots[j].x);
        }
        result += roots[i].y * coeff;
    }
    return (long long)(result + (result > 0 ? 0.5 : -0.5));
}

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cerr << "Usage: " << argv[0] << " <input_json_file>" << std::endl;
        return 1;
    }
    std::string input_file = argv[1];
    std::vector<Root> roots = parse_roots(input_file);
    if (roots.empty()) {
        std::cout << "File: " << input_file << "  Constant c (Lagrange): -1" << std::endl;
        return 0;
    }
    long long c = lagrange_at_zero(roots);
    std::cout << "File: " << input_file << "  Constant c (Lagrange): " << c << std::endl;
    return 0;
}
