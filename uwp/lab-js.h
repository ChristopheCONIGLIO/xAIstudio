#pragma once
#include <string>
#include <vector>

namespace core117::labjs {
struct Case { const char* args; const char* expected; };
struct Exercise {
    const char* title;
    const char* spec;
    const char* buggy;
    std::vector<Case> cases;
};
struct CaseResult { bool pass; std::string error; };
const std::vector<Exercise>& exercises();
std::vector<CaseResult> evaluate(const Exercise& exercise, std::string answer);
}
