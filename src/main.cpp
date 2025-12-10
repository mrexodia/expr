#include <expr.hpp>

#if defined(__clang__) || defined(__GNUC__)
#define ALWAYS_INLINE __attribute__((always_inline))
#elif defined(_MSC_VER)
#define ALWAYS_INLINE __forceinline
#else
#define ALWAYS_INLINE
#endif

template <class T> T inline ALWAYS_INLINE mba_2var_add(T x, T y) {
  return -2 * ~(x | y) - 2 * ~(x | ~y) + (x ^ y) + 2 * ~(x & ~y);
}

template <class T> T inline ALWAYS_INLINE mba_3var_add(T x, T y, T z) {
  return 2 * (z ^ (x | (~y | z))) - (~(x & y) & (x ^ (y ^ z))) +
         mba_2var_add(
             -3 * ~(x | (y ^ z)),
             mba_2var_add(
                 -(z ^ (x & (~y | z))),
                 mba_2var_add(
                     -3 * (y ^ ~(x & (y | z))),
                     mba_2var_add(~(x & (y ^ z)),
                                  mba_2var_add<T>(3 * (~(x ^ y) | (x ^ z)),
                                                  (z | ~(x | ~y)))))));
}

int main() {
  puts("Context::test()");
  ExprContext ctx;
  auto x = ctx.add(new ExprVar("x", 64));
  auto y = ctx.add(new ExprVar("y", 64));
  auto z = ctx.add(new ExprVar("z", 64));
  // auto z = ctx.add(new Var("z"));
  auto mba = mba_2var_add(x, y);
  auto result = EvalExprVisitor({
                                    {"x", 40},
                                    {"y", 2},
                                })
                    .visit(mba);
  printf("result: %" PRId64 " = %" PRId64 "\n", result,
         mba_2var_add<ExprConst::Type>(40, 2));
  puts(mba->to_string().c_str());
  SMTExprVisitor smtVisitor;
  puts(smtVisitor.visit(mba_3var_add(x, y, z)).c_str());
}
