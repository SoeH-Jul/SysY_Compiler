#ifndef __MIDDLEEND_PASS_MEM_CALL_FRE_BB_H__
#define __MIDDLEEND_PASS_MEM_CALL_FRE_BB_H__

#include <interfaces/middleend/pass.h>
#include <string>
#include <unordered_map>

namespace ME
{
    class MemCallFREBBPass : public ModulePass
    {
      public:
        MemCallFREBBPass()  = default;
        ~MemCallFREBBPass() = default;

        void runOnModule(Module& module) override;
        void runOnFunction(Function& function) override;

      private:
        std::unordered_map<std::string, bool> pureFuncMap_;
    };
}  // namespace ME

#endif  // __MIDDLEEND_PASS_MEM_CALL_FRE_BB_H__
