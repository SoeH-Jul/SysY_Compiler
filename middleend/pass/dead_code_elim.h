#ifndef __MIDDLEEND_PASS_DEAD_CODE_ELIM_H__
#define __MIDDLEEND_PASS_DEAD_CODE_ELIM_H__

#include <interfaces/middleend/pass.h>

namespace ME
{
    class DeadCodeElimPass : public ModulePass
    {
      public:
        DeadCodeElimPass()  = default;
        ~DeadCodeElimPass() = default;

        void runOnModule(Module& module) override;
        void runOnFunction(Function& function) override;

      private:
        bool removeTrivialLoops(Function& function);
        bool eliminateDeadInstructions(Function& function);
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_DEAD_CODE_ELIM_H__
