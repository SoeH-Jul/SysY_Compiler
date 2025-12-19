#ifndef __MIDDLEEND_PASS_SCALAR_LICM_H__
#define __MIDDLEEND_PASS_SCALAR_LICM_H__

#include <interfaces/middleend/pass.h>

namespace ME
{
    class ScalarLICMPass : public ModulePass
    {
      public:
        ScalarLICMPass()  = default;
        ~ScalarLICMPass() = default;

        void runOnModule(Module& module) override;
        void runOnFunction(Function& function) override;
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_SCALAR_LICM_H__
