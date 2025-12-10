#include <cstdint>
#include <cstdio>
#include <cinttypes>
#include <string>
#include <vector>
#include <stdexcept>
#include <unordered_map>

struct ExprContext;
struct ExprBase;

struct ExprRef {
  ExprContext *ctx = nullptr;
  ExprBase *expr = nullptr;

  ExprBase *operator->() {
    return expr;
  }

  const ExprBase *operator->() const {
    return expr;
  }
};

using Vars = std::unordered_map<std::string, ExprRef>;

struct ExprBase {
  size_t size = 0;
  ExprBase() = default;
  explicit ExprBase(size_t size)
    : size(size) {
  }
  virtual ~ExprBase() = default;
  virtual std::string to_string() const = 0;
  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) = 0;
};

struct ExprContext {
  std::vector<ExprBase *> exprs;

  ExprRef add(ExprBase *expr) {
    return ExprRef{this, expr};
  }
};

struct ExprConst : ExprBase {
  using Type = int64_t;
  Type value = 0;

  ExprConst() = default;

  explicit ExprConst(Type value, size_t size)
    : ExprBase(size)
    , value(value) {
  }

  std::string to_string() const override {
    return std::to_string(value);
  }

  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) override {
    return ExprRef{&ctx, this};
  }
};

struct ExprVar : ExprBase {
  std::string name;
  size_t size = 0;

  ExprVar() = default;

  explicit ExprVar(std::string name, size_t size)
    : ExprBase(size)
    , name(std::move(name)) {
  }

  std::string to_string() const override {
    return name;
  }

  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) override {
    if (vars.count(name)) {
      return vars.at(name);
    } else {
      return ExprRef{&ctx, this};
    }
  }
};

struct ExprUnOp : ExprBase {
  enum Ops {
    None,
    Neg,
    Not,
  };

  static std::string op_name(Ops op) {
    switch (op) {
    case None:
      return "<none>";
    case Neg:
      return "-";
    case Not:
      return "~";
    default:
      return "<unknown:" + std::to_string((int)op) + ">";
    }
  }

  Ops op = None;
  ExprRef rhs;
  size_t size = 0;

  ExprUnOp() = default;

  ExprUnOp(Ops op, ExprRef rhs)
    : ExprBase(rhs->size)
    , op(op)
    , rhs(rhs) {
  }

  std::string to_string() const override {
    return op_name(op) + rhs->to_string();
  }

  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) override {
    return {};
  }
};

struct ExprBinOp : ExprBase {
  enum Ops {
    None,
    Add,
    Sub,
    Mul,
    Or,
    And,
    Xor,
    Shl,
  };

  static std::string op_name(Ops op) {
    switch (op) {
    case None:
      return "<none>";
    case Add:
      return "+";
    case Sub:
      return "-";
    case Mul:
      return "*";
    case Or:
      return "|";
    case And:
      return "&";
    case Xor:
      return "^";
    case Shl:
      return "<<";
    default:
      return "<unknown:" + std::to_string((int)op) + ">";
    }
  }

  Ops op = None;
  ExprRef lhs;
  ExprRef rhs;

  ExprBinOp() = default;

  ExprBinOp(Ops op, ExprRef lhs, ExprRef rhs)
    : ExprBase(lhs->size)
    , op(op)
    , lhs(lhs)
    , rhs(rhs) {
    if (size != rhs->size) {
      throw std::runtime_error("Mismatched sizes");
    }
  }

  std::string to_string() const override {
    return "(" + lhs->to_string() + op_name(op) + rhs->to_string() + ")";
  }

  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) override {
    return {};
  }
};

struct ExprZext : ExprBase {
  ExprRef rhs;

  ExprZext() = default;

  explicit ExprZext(ExprRef rhs, size_t newsize)
    : ExprBase(newsize)
    , rhs(rhs) {
  }

  std::string to_string() const override {
    return "zext:" + std::to_string(size) + "(" + rhs->to_string() + ")";
  }

  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) override {
    return {};
  }
};

struct ExprICmp : ExprBase {
  enum Ops {
    None,
    Eq,
  };

  static std::string op_name(Ops op) {
    switch (op) {
    case None:
      return "<none>";
    case Eq:
      return "==";
    default:
      return "<unknown:" + std::to_string((int)op) + ">";
    }
  }

  Ops op = None;
  ExprRef lhs;
  ExprRef rhs;

  ExprICmp() = default;

  ExprICmp(Ops op, ExprRef lhs, ExprRef rhs)
    : ExprBase(1)
    , op(op)
    , lhs(lhs)
    , rhs(rhs) {
    if (lhs->size != rhs->size) {
      throw std::runtime_error("Mismatched sizes");
    }
  }

  std::string to_string() const override {
    return "(" + lhs->to_string() + op_name(op) + rhs->to_string() + ")";
  }

  virtual ExprRef eval(ExprContext &ctx, const Vars &vars) override {
    return {};
  }
};

inline ExprRef operator+(const ExprRef &lhs, const ExprRef &rhs) {
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::Add, lhs, rhs));
}

inline ExprRef operator-(const ExprRef &lhs, const ExprRef &rhs) {
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::Sub, lhs, rhs));
}

inline ExprRef operator|(const ExprRef &lhs, const ExprRef &rhs) {
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::Or, lhs, rhs));
}

inline ExprRef operator&(const ExprRef &lhs, const ExprRef &rhs) {
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::And, lhs, rhs));
}

inline ExprRef operator^(const ExprRef &lhs, const ExprRef &rhs) {
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::Xor, lhs, rhs));
}

inline ExprRef operator*(const ExprRef &lhs, const ExprRef &rhs) {
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::Mul, lhs, rhs));
}

inline ExprRef operator*(ExprConst::Type n, const ExprRef &rhs) {
  auto lhs = rhs.ctx->add(new ExprConst(n, rhs->size));
  return lhs.ctx->add(new ExprBinOp(ExprBinOp::Mul, lhs, rhs));
}

inline ExprRef operator~(const ExprRef &rhs) {
  return rhs.ctx->add(new ExprUnOp(ExprUnOp::Not, rhs));
}

inline ExprRef operator-(const ExprRef &rhs) {
  return rhs.ctx->add(new ExprUnOp(ExprUnOp::Neg, rhs));
}

template <class Result> struct ExprVisitor {
  virtual ~ExprVisitor() = default;
  virtual Result visitConst(const ExprConst &exprConst) = 0;
  virtual Result visitVar(const ExprVar &exprVar) = 0;
  virtual Result visitUnOp(const ExprUnOp &exprUnOp, Result rhs) = 0;
  virtual Result visitBinOp(const ExprBinOp &exprBinOp, Result lhs, Result rhs) = 0;
  virtual Result visitZext(const ExprZext &exprZext, Result rhs) = 0;
  virtual Result visitICmp(const ExprICmp &exprICmp, Result lhs, Result rhs) = 0;

  Result visit(ExprRef ref) {
    std::unordered_map<ExprBase *, Result> cache;
    return visitCache(cache, ref);
  }

private:
  Result visitCache(std::unordered_map<ExprBase *, Result> &cache, ExprRef ref) {
    auto itr = cache.find(ref.expr);
    if (itr == cache.end()) {
      auto result = [&] {
        if (auto eConst = dynamic_cast<ExprConst *>(ref.expr)) {
          return visitConst(*eConst);
        } else if (auto eVar = dynamic_cast<ExprVar *>(ref.expr)) {
          return visitVar(*eVar);
        } else if (auto eUnOp = dynamic_cast<ExprUnOp *>(ref.expr)) {
          return visitUnOp(*eUnOp, visitCache(cache, eUnOp->rhs));
        } else if (auto eBinOp = dynamic_cast<ExprBinOp *>(ref.expr)) {
          return visitBinOp(*eBinOp,
            visitCache(cache, eBinOp->lhs),
            visitCache(cache, eBinOp->rhs));
        } else if (auto eZext = dynamic_cast<ExprZext *>(ref.expr)) {
          return visitZext(*eZext, visitCache(cache, eZext->rhs));
        } else if (auto eICmp = dynamic_cast<ExprICmp *>(ref.expr)) {
          return visitICmp(*eICmp, visitCache(cache, eICmp->lhs), visitCache(cache, eICmp->rhs));
        } else {
          throw std::runtime_error("Unknown expression type");
        }
      }();
      itr = cache.emplace(ref.expr, result).first;
    }
    return itr->second;
  }
};

struct EvalExprVisitor : ExprVisitor<ExprConst::Type> {
  std::unordered_map<std::string, ExprConst::Type> vars;

  explicit EvalExprVisitor(std::unordered_map<std::string, ExprConst::Type> vars)
    : vars(std::move(vars)) {
  }

  ExprConst::Type visitConst(const ExprConst &exprConst) override {
    return exprConst.value;
  }

  ExprConst::Type visitVar(const ExprVar &exprVar) override {
    return vars.at(exprVar.name);
  }

  ExprConst::Type visitUnOp(const ExprUnOp &exprUnOp, ExprConst::Type rhs) override {
    switch (exprUnOp.op) {
    case ExprUnOp::Neg:
      return -rhs;
    case ExprUnOp::Not:
      return ~rhs;
    default:
      throw std::runtime_error("Unknown unary operator");
    }
  }

  ExprConst::Type visitBinOp(const ExprBinOp &exprBinOp,
    ExprConst::Type lhs,
    ExprConst::Type rhs) override {
    switch (exprBinOp.op) {
    case ExprBinOp::Add:
      return lhs + rhs;
    case ExprBinOp::Sub:
      return lhs - rhs;
    case ExprBinOp::Mul:
      return lhs * rhs;
    case ExprBinOp::Or:
      return lhs | rhs;
    case ExprBinOp::And:
      return lhs & rhs;
    case ExprBinOp::Xor:
      return lhs ^ rhs;
    case ExprBinOp::Shl:
      return lhs << rhs;
    default:
      throw std::runtime_error("Unknown binary operator");
    }
  }

  ExprConst::Type visitZext(const ExprZext &exprZext, ExprConst::Type rhs) override {
    return rhs;
  }

  ExprConst::Type visitICmp(const ExprICmp &exprICmp,
    ExprConst::Type lhs,
    ExprConst::Type rhs) override {
    switch (exprICmp.op) {
    case ExprICmp::Eq:
      return lhs == rhs;
    default:
      throw std::runtime_error("Unknown ICmp predicate");
    }
  }
};

struct SMTExprVisitor : ExprVisitor<std::string> {
  std::string visitConst(const ExprConst &exprConst) override {
    char temp[64] = "";
    switch (exprConst.size) {
    case 8:
      sprintf(temp, "#x%02" PRIX8, (uint8_t)exprConst.value);
      break;
    case 16:
      sprintf(temp, "#x%04" PRIX16, (uint16_t)exprConst.value);
      break;
    case 32:
      sprintf(temp, "#x%08" PRIX32, (uint32_t)exprConst.value);
      break;
    case 64:
      sprintf(temp, "#x%016" PRIX64, (uint64_t)exprConst.value);
      break;
    default:
      throw std::runtime_error("Unsupported size!");
    }
    return temp;
  }

  std::string visitVar(const ExprVar &exprVar) override {
    return exprVar.name;
  }

  std::string visitUnOp(const ExprUnOp &exprUnOp, std::string rhs) override {
    switch (exprUnOp.op) {
    case ExprUnOp::Neg:
      return "(bvneg " + rhs + ")";
    case ExprUnOp::Not:
      return "(bvnot " + rhs + ")";
    default:
      throw std::runtime_error("Unknown unary operator");
    }
  }

  std::string visitBinOp(const ExprBinOp &exprBinOp, std::string lhs, std::string rhs) override {
    switch (exprBinOp.op) {
    case ExprBinOp::Add:
      return "(bvadd " + lhs + " " + rhs + ")";
    case ExprBinOp::Sub:
      return "(bvsub " + lhs + " " + rhs + ")";
    case ExprBinOp::Mul:
      return "(bvmul " + lhs + " " + rhs + ")";
    case ExprBinOp::Or:
      return "(bvor " + lhs + " " + rhs + ")";
    case ExprBinOp::And:
      return "(bvand " + lhs + " " + rhs + ")";
    case ExprBinOp::Xor:
      return "(bvxor " + lhs + " " + rhs + ")";
    case ExprBinOp::Shl:
      return "(bvshl " + lhs + " " + rhs + ")";
    default:
      throw std::runtime_error("Unknown binary operator");
    }
  }

  std::string visitZext(const ExprZext &exprZext, std::string rhs) override {
    return "((_ zero_extend " + std::to_string(exprZext.size - exprZext.rhs->size) + ") " + rhs +
           ")";
  }

  std::string visitICmp(const ExprICmp &exprICmp, std::string lhs, std::string rhs) override {
    switch (exprICmp.op) {
    case ExprICmp::Eq:
      return "(ite (= " + lhs + " " + rhs + ") #b1 #b0)";
    default:
      throw std::runtime_error("Unknown ICmp predicate");
    }
  }
};
