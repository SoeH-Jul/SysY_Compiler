#ifndef __MIDDLEEND_PASS_AGGRESSIVE_DCE_H__
#define __MIDDLEEND_PASS_AGGRESSIVE_DCE_H__

#include <interfaces/middleend/pass.h>

namespace ME
{
    class AggressiveDCEPass : public FunctionPass
    {
      public:
        AggressiveDCEPass()  = default;
        ~AggressiveDCEPass() override = default;

        void runOnFunction(Function& function) override;

      private:
        bool eliminate(Function& function);
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_AGGRESSIVE_DCE_H__
