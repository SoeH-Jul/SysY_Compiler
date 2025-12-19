#ifndef __MIDDLEEND_PASS_SCALAR_CSE_H__
#define __MIDDLEEND_PASS_SCALAR_CSE_H__

#include <interfaces/middleend/pass.h>

namespace ME
{
    class ScalarCSEPass : public ModulePass
    {
      public:
        ScalarCSEPass()  = default;
        ~ScalarCSEPass() = default;

        void runOnModule(Module& module) override;
        void runOnFunction(Function& function) override;
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_SCALAR_CSE_H__
