#pragma once

#include <string>

namespace eunomia {

enum class ContractType {
    DOC,
    UOC,
    PLB_FAR
};

struct BarrierParams {
    double S0 = 100.0;
    double K = 100.0;
    double r = 0.05;
    double sigma = 0.20;
    double T = 1.0;
    double H = 90.0;
    ContractType type = ContractType::DOC;
};

std::string contract_name(ContractType t, double H);
double bs_call(double S, double K, double r, double sigma, double T);
double doc_continuous(double S0, double K, double r, double sigma, double T, double H);
double uoc_continuous(double S0, double K, double r, double sigma, double T, double H);
double barrier_continuous(const BarrierParams& p);

double compute_bgk_beta();
double bgk_shifted_barrier(const BarrierParams& p, int m, double beta, int sign_override = 0);
double barrier_bgk(const BarrierParams& p, int m, double beta, int sign_override = 0);

}  // namespace eunomia
