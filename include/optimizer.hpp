#ifndef MINIC_OPTIMIZER_HPP
#define MINIC_OPTIMIZER_HPP

#include "ast.hpp"

namespace minic {

struct OptStats {
    int constantFoldings = 0;
    int algebraicSimplifications = 0;
    int deadBranchesEliminated = 0;
    int unreachableStmtsEliminated = 0;

    int total() const {
        return constantFoldings + algebraicSimplifications +
               deadBranchesEliminated + unreachableStmtsEliminated;
    }
};

class Optimizer {
public:
    OptStats optimize(Program& program);

private:
    OptStats stats_;

    ExprPtr optimizeExpr(ExprPtr expr);
    void optimizeStmtList(std::vector<StmtPtr>& list);
    void optimizeBlock(BlockStmt& block);
};

}  // namespace minic

#endif  // MINIC_OPTIMIZER_HPP
