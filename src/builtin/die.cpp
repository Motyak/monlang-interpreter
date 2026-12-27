#include <monlang-interpreter/builtin/die.h>

/* impl only */

#include <monlang-interpreter/interpret.h>
#include <monlang-interpreter/InterpretError.h>
#include <monlang-interpreter/ProgramAssertion.h>
#include <monlang-interpreter/builtin/prim_ctors.h>

#include <utils/mem-utils.h>
#include <utils/mystl/mystring.h>
#include <utils/mystl/myvector.h>

#define unless(x) if (!(x))

extern uint64_t builtin_lambda_id; // defined in src/interpret.cpp

const value_t builtin::die __attribute__((init_priority(3000))) = new_ prim_value_t{prim_value_t::Lambda{
    builtin_lambda_id++,
    IntConst::ZERO,
    [] [[noreturn]] (const my::vector<FlattenArg>& args) -> value_t {
        unless (args.size() <= 1) throw InterpretError("die() takes at most 1 argument");
        my::string msg;
        if (args.size() == 1) {
            auto argVal = evaluateValue(args.at(0).expr, args.at(0).env);
            msg = builtin::prim_ctor::Str_(argVal);
        }
        throw ProgramAssertion(msg);
    }
}};
