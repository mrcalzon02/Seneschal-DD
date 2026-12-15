#include "audit_tool.hpp"
#include <iostream>
int main(int argc,char** argv) {
    return seneschal::run_content_audit(std::vector<std::string>(argv+1,argv+argc),std::cout);
}
