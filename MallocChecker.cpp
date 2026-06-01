#include "clang/Frontend/FrontendPluginRegistry.h"
#include "clang/AST/ASTConsumer.h"
#include "clang/AST/RecursiveASTVisitor.h"
#include "clang/Frontend/CompilerInstance.h"
#include "clang/AST/Stmt.h"
#include "clang/AST/Expr.h"
#include <set>
#include <string>

using namespace clang;

// ─── Visitor: walks the AST ───────────────────────────────────────────────
class MallocVisitor : public RecursiveASTVisitor<MallocVisitor> {
  ASTContext      &Ctx;
  DiagnosticsEngine &Diags;

  // Stores variable names that have been NULL-checked
  std::set<std::string> checkedVars;

public:
  MallocVisitor(ASTContext &Ctx, DiagnosticsEngine &Diags)
    : Ctx(Ctx), Diags(Diags) {}

  // ── 1. Detect NULL checks like: if (p == NULL) / if (!p) ──────────────
  bool VisitIfStmt(IfStmt *IS) {
    Expr *cond = IS->getCond()->IgnoreParenImpCasts();

    // Case A: if (!p)
    if (auto *UO = dyn_cast<UnaryOperator>(cond)) {
      if (UO->getOpcode() == UO_LNot) {
        if (auto *DRE = dyn_cast<DeclRefExpr>(
                UO->getSubExpr()->IgnoreParenImpCasts()))
          checkedVars.insert(DRE->getNameInfo().getAsString());
      }
    }

    // Case B: if (p == NULL) or if (NULL == p)
    if (auto *BO = dyn_cast<BinaryOperator>(cond)) {
      if (BO->getOpcode() == BO_EQ) {
        Expr *lhs = BO->getLHS()->IgnoreParenImpCasts();
        Expr *rhs = BO->getRHS()->IgnoreParenImpCasts();

        auto markIfNull = [&](Expr *maybeDRE, Expr *maybeNull) {
          bool isNull = maybeNull->isNullPointerConstant(
              Ctx, Expr::NPC_ValueDependentIsNull) != Expr::NPCK_NotNull;
          if (isNull)
            if (auto *DRE = dyn_cast<DeclRefExpr>(maybeDRE))
              checkedVars.insert(DRE->getNameInfo().getAsString());
        };

        markIfNull(lhs, rhs);
        markIfNull(rhs, lhs);
      }
    }
    return true;
  }

  // ── 2. Detect: int *p = malloc(...) ───────────────────────────────────
  bool VisitVarDecl(VarDecl *VD) {
    if (!VD->hasInit()) return true;

    Expr *init = VD->getInit()->IgnoreParenImpCasts();
    if (auto *call = dyn_cast<CallExpr>(init)) {
      if (auto *FD = call->getDirectCallee()) {
        if (FD->getNameAsString() == "malloc") {
          std::string varName = VD->getNameAsString();

          // Delay check — give VisitIfStmt a chance to run first
          // We re-check after full traversal via a deferred list
          deferredChecks.push_back({varName, VD->getBeginLoc()});
        }
      }
    }
    return true;
  }

  // ── 3. Detect: p = malloc(...) (assignment, not declaration) ──────────
  bool VisitBinaryOperator(BinaryOperator *BO) {
    if (!BO->isAssignmentOp()) return true;

    Expr *rhs = BO->getRHS()->IgnoreParenImpCasts();
    if (auto *call = dyn_cast<CallExpr>(rhs)) {
      if (auto *FD = call->getDirectCallee()) {
        if (FD->getNameAsString() == "malloc") {
          if (auto *DRE = dyn_cast<DeclRefExpr>(
                  BO->getLHS()->IgnoreParenImpCasts())) {
            std::string varName = DRE->getNameInfo().getAsString();
            deferredChecks.push_back({varName, BO->getBeginLoc()});
          }
        }
      }
    }
    return true;
  }

  // ── 4. Call this after full traversal to emit warnings ────────────────
  void reportUnchecked() {
    unsigned diagID = Diags.getCustomDiagID(
        DiagnosticsEngine::Warning,
        "malloc return value is not checked for NULL — possible null dereference");

    for (auto &[varName, loc] : deferredChecks) {
      if (checkedVars.find(varName) == checkedVars.end()) {
        Diags.Report(loc, diagID);
      }
    }
  }

private:
  std::vector<std::pair<std::string, SourceLocation>> deferredChecks;
};

// ─── ASTConsumer: entry point called by Clang ─────────────────────────────
class MallocCheckerConsumer : public ASTConsumer {
  CompilerInstance &CI;
public:
  MallocCheckerConsumer(CompilerInstance &CI) : CI(CI) {}

  void HandleTranslationUnit(ASTContext &Ctx) override {
    MallocVisitor visitor(Ctx, CI.getDiagnostics());
    visitor.TraverseDecl(Ctx.getTranslationUnitDecl());
    visitor.reportUnchecked();
  }
};

// ─── Plugin Registration ───────────────────────────────────────────────────
class MallocCheckerAction : public PluginASTAction {
public:
  std::unique_ptr<ASTConsumer>
  CreateASTConsumer(CompilerInstance &CI, StringRef) override {
    return std::make_unique<MallocCheckerConsumer>(CI);
  }

  bool ParseArgs(const CompilerInstance &,
                 const std::vector<std::string> &) override {
    return true;
  }

  ActionType getActionType() override {
    return AddAfterMainAction;
  }
};

static FrontendPluginRegistry::Add<MallocCheckerAction>
    X("malloc-checker", "Check for unchecked malloc return values");
