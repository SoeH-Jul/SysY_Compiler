#ifndef __MIDDLEEND_PASS_TAIL_CALL_OPT_H__
#define __MIDDLEEND_PASS_TAIL_CALL_OPT_H__

#include <interfaces/middleend/pass.h>

namespace ME
{
    class TailCallOptPass : public FunctionPass
    {
      public:
        TailCallOptPass()  = default;
        ~TailCallOptPass() override = default;

        void runOnFunction(Function& function) override;

      private:
        bool eliminateTailRecursion(Function& function);
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_TAIL_CALL_OPT_H__
