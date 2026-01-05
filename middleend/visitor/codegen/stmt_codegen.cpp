// ==========================
//   ast_codegen.cpp (FULL)
// ==========================

#include <middleend/visitor/codegen/ast_codegen.h>
#include <frontend/ast/stmt.h>
#include <frontend/ast/decl.h>

namespace ME {

static DataType inferRegType(Function* func, size_t reg)
{
    if (!func) return DataType::UNK;
    for (auto& [bid, blk] : func->blocks)
    {
        for (auto* inst : blk->insts)
        {
            if (!inst) continue;
            switch (inst->opcode)
            {
                case Operator::LOAD: {
                    auto* i = static_cast<LoadInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return i->dt;
                    break;
                }
                case Operator::ALLOCA: {
                    auto* i = static_cast<AllocaInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return DataType::PTR;
                    break;
                }
                case Operator::GETELEMENTPTR: {
                    auto* i = static_cast<GEPInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return DataType::PTR;
                    break;
                }
                case Operator::CALL: {
                    auto* i = static_cast<CallInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return i->retType;
                    break;
                }
                case Operator::ICMP:
                case Operator::FCMP: {
                    // icmp/fcmp always produce i1
                    auto* i = static_cast<IcmpInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return DataType::I1;
                    break;
                }
                case Operator::ZEXT: {
                    auto* i = static_cast<ZextInst*>(inst);
                    if (i->dest && i->dest->getType() == OperandType::REG && i->dest->getRegNum() == reg) return i->to;
                    break;
                }
                case Operator::SITOFP: {
                    auto* i = static_cast<SI2FPInst*>(inst);
                    if (i->dest && i->dest->getType() == OperandType::REG && i->dest->getRegNum() == reg) return DataType::F32;
                    break;
                }
                case Operator::FPTOSI: {
                    auto* i = static_cast<FP2SIInst*>(inst);
                    if (i->dest && i->dest->getType() == OperandType::REG && i->dest->getRegNum() == reg) return DataType::I32;
                    break;
                }
                case Operator::PHI: {
                    auto* i = static_cast<PhiInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return i->dt;
                    break;
                }
                case Operator::ADD:
                case Operator::SUB:
                case Operator::MUL:
                case Operator::DIV:
                case Operator::MOD:
                case Operator::FADD:
                case Operator::FSUB:
                case Operator::FMUL:
                case Operator::FDIV: {
                    auto* i = static_cast<ArithmeticInst*>(inst);
                    if (i->res && i->res->getType() == OperandType::REG && i->res->getRegNum() == reg) return i->dt;
                    break;
                }
                default: break;
            }
        }
    }
    return DataType::UNK;
}

// ==========================
// ExprStmt
// ==========================
void ASTCodeGen::visit(FE::AST::ExprStmt &node, Module *m) {
    if (!node.expr) return;
    apply(*this, *node.expr, m);
}

// ==========================
// Function Declaration
// ==========================
void ASTCodeGen::visit(FE::AST::FuncDeclStmt &node, Module *m) {
    ASSERT(node.entry && "FuncDeclStmt has null entry");
    ASSERT(node.retType && "FuncDeclStmt has null retType");

    DataType retType = convert(node.retType);
    std::string funcName = node.entry->getName();

    FuncDefInst *funcDef = new FuncDefInst(retType, funcName);
    Function *func = new Function(funcDef);

    enterFunc(func);
    name2reg.resetToRoot();

    // Build argument list
    FuncDefInst::argList argList;
    if (node.params) {
        for (auto *param : *(node.params)) {
            if (!param) continue;
            DataType paramType = convert(param->type);
            // 数组参数应该作为指针传递
            if (param->dims && !param->dims->empty()) {
                paramType = DataType::PTR;
            }
            size_t argReg = getNewRegId();
            argList.push_back({paramType, getRegOperand(argReg)});
        }
    }
    funcDef->argRegs = argList;

    Block *entryBlock = createBlock();
    Block *startBlock = createBlock();
    funcEntryLabel = entryBlock->blockId;
    funcStartLabel = startBlock->blockId;
    enterBlock(entryBlock);

    // Process parameters
    if (node.params) {
        size_t idx = 0;
        for (auto *param : *(node.params)) {
            if (!param || !param->entry) continue;

            DataType paramType = convert(param->type);
            std::vector<int> dims;
            bool isArray = false;

            if (param->dims && !param->dims->empty()) {
                isArray = true;
                for (size_t i = 1; i < param->dims->size(); i++) {
                    auto *dimExpr = (*param->dims)[i];
                    if (dimExpr && dimExpr->attr.val.isConstexpr)
                        dims.push_back(dimExpr->attr.val.value.getInt());
                }
            }

            size_t paramPtrReg = getNewRegId();
            AllocaInst *allocaInst;
            
            if (isArray) {
                // 数组参数作为指针传递，需要分配指针空间
                allocaInst = createAllocaInst(DataType::PTR, paramPtrReg);
            } else {
                allocaInst = createAllocaInst(paramType, paramPtrReg);
            }

            insert(allocaInst);
            name2reg.addSymbol(param->entry, paramPtrReg);

            FE::AST::VarAttr attr;
            attr.type = param->type;
            attr.isConstDecl = false;
            if (isArray) {
                // 对于数组参数，使用 {-1} 作为特殊标志，表示这是数组参数（指针类型）
                attr.arrayDims = {-1};
                if (!dims.empty()) {
                    // 如果有后续维度，添加到 arrayDims 中
                    attr.arrayDims.insert(attr.arrayDims.end(), dims.begin(), dims.end());
                }
            }
            reg2attr[paramPtrReg] = attr;

            paramPtrTab[idx] = isArray;

            if (idx < argList.size()) {
                size_t passedReg = argList[idx].second->getRegNum();
                DataType storeType = isArray ? DataType::PTR : paramType;
                StoreInst *storeInst =
                    createStoreInst(storeType, passedReg, getRegOperand(paramPtrReg));
                insert(storeInst);
            }

            idx++;
        }
    }

    Block *savedPrologue = curBlock;
    enterBlock(funcStartLabel);
    if (node.body) apply(*this, *node.body, m);
    enterBlock(savedPrologue);
    Block* eblk = getBlock(funcEntryLabel);
    if (eblk->insts.empty() || !eblk->insts.back()->isTerminator())
        insert(createBranchInst(funcStartLabel));

    for (auto &[id, blk] : func->blocks) {
        if (blk->insts.empty() || !blk->insts.back()->isTerminator()) {
            Block *saved = curBlock;
            enterBlock(blk);
            if (retType == DataType::VOID)
                insert(createRetInst());
            else if (retType == DataType::F32)
                insert(createRetInst(0.0f));
            else
                insert(createRetInst(0));
            curBlock = saved;
        }
    }

    m->functions.push_back(func);
    exitFunc();
}

// ==========================
// Variable Declaration
// ==========================
void ASTCodeGen::visit(FE::AST::VarDeclStmt &node, Module *m) {
    if (node.decl) apply(*this, *node.decl, m);
}

// ==========================
// BlockStmt — FIXED
// ==========================
void ASTCodeGen::visit(FE::AST::BlockStmt &node, Module *m) {
    name2reg.enterScope();

    if (node.stmts) {
        for (auto *stmt : *(node.stmts)) {
            if (!stmt) continue;

            // 注意：只有在此 block 是“语法块”而不是 loop/endBlock 时，才创建新块
            // 避免破坏循环/if 的 CFG 结构
            if (curBlock &&
                curBlock->insts.size() &&
                curBlock->insts.back()->isTerminator() &&
                !curFunc->isLoopStartBlock(curBlock) &&
                !curFunc->isLoopEndBlock(curBlock))       // ⭐ 关键新增
            {
                Block *nb = createBlock();
                enterBlock(nb);
            }

            apply(*this, *stmt, m);
        }
    }

    name2reg.exitScope();
}


// ==========================
// ReturnStmt
// ==========================
void ASTCodeGen::visit(FE::AST::ReturnStmt &node, Module *m) {
    ASSERT(curFunc && "ReturnStmt outside function");

    DataType funcRetType = curFunc->funcDef->retType;

    if (node.retExpr) {
        apply(*this, *node.retExpr, m);
        size_t retReg = getMaxReg();
        DataType exprType = convert(node.retExpr->attr.val.value.type);

        // If the produced IR value is actually i1 (e.g., icmp/fcmp/logical ops),
        // but the function expects i32, make it 0/1 explicitly.
        if (funcRetType == DataType::I32)
        {
            DataType produced = inferRegType(curFunc, retReg);
            if (produced == DataType::I1 && exprType == DataType::I32)
            {
                auto conv = createTypeConvertInst(DataType::I1, DataType::I32, retReg);
                for (auto* i : conv) insert(i);
                retReg = getMaxReg();
                exprType = DataType::I32;
            }
        }

        if (exprType != funcRetType) {
            auto conv = createTypeConvertInst(exprType, funcRetType, retReg);
            for (auto *i : conv) insert(i);
            retReg = getMaxReg();
        }

        insert(createRetInst(funcRetType, retReg));
    } else {
        if (funcRetType != DataType::VOID)
            ERROR("Return without value in non-void function");
        insert(createRetInst());
    }
}

// ==========================
// WhileStmt — FULL CFG FIXED
// ==========================
void ASTCodeGen::visit(FE::AST::WhileStmt &node, Module *m) {
    ASSERT(curFunc);

    // 创建一个新的基本块用于处理循环体中的变量声明
    Block *varDeclBlk = createBlock();
    Block *condBlk = createBlock();
    Block *bodyBlk = createBlock();
    Block *endBlk = createBlock();

    size_t varDeclLabel = varDeclBlk->blockId;
    size_t condLabel = condBlk->blockId;
    size_t bodyLabel = bodyBlk->blockId;
    size_t endLabel  = endBlk->blockId;

    size_t oldStart = curFunc->loopStartLabel;
    size_t oldEnd   = curFunc->loopEndLabel;

    curFunc->loopStartLabel = condLabel;
    curFunc->loopEndLabel   = endLabel;

    // jump to varDecl block (只在循环开始前执行一次)
    if (curBlock->insts.empty() || !curBlock->insts.back()->isTerminator())
        insert(createBranchInst(varDeclLabel));

    // varDecl block: 只处理alloca，不处理初始化
    enterBlock(varDeclBlk);
    if (node.body) {
        auto* blockBody = dynamic_cast<FE::AST::BlockStmt*>(node.body);
        if (blockBody && blockBody->stmts) {
            // 只处理直接在当前循环体中的变量声明（第一层语句）
            // 不递归处理嵌套循环中的变量声明，嵌套循环会自己处理
            for (auto* stmt : *(blockBody->stmts)) {
                if (!stmt) continue;
                auto* varDeclStmt = dynamic_cast<FE::AST::VarDeclStmt*>(stmt);
                if (varDeclStmt && varDeclStmt->decl) {
                    // 只处理alloca，不处理初始化
                    // 我们需要手动处理变量声明，只生成alloca指令
                    for (auto* declarator : *(varDeclStmt->decl->decls)) {
                        if (!declarator) continue;
                        auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(declarator->lval);
                        if (!lval || !lval->entry) continue;
                        
                        FE::Sym::Entry* entry = lval->entry;
                        FE::AST::VarAttr attr;
                        attr.type = varDeclStmt->decl->type;
                        attr.isConstDecl = varDeclStmt->decl->isConstDecl;
                        
                        if (lval->indices) {
                            for (auto* idxExpr : *(lval->indices)) {
                                if (idxExpr && idxExpr->attr.val.isConstexpr) {
                                    attr.arrayDims.push_back(idxExpr->attr.val.value.getInt());
                                }
                            }
                        }
                        
                        DataType varType = convert(attr.type);
                        size_t ptrReg = getNewRegId();
                        AllocaInst* allocaInst;
                        
                        if (lval->indices && !lval->indices->empty()) {
                            std::vector<int> dims;
                            for (auto* idxExpr : *(lval->indices)) {
                                if (idxExpr && idxExpr->attr.val.isConstexpr) {
                                    dims.push_back(idxExpr->attr.val.value.getInt());
                                }
                            }
                            allocaInst = createAllocaInst(varType, ptrReg, dims);
                        } else {
                            allocaInst = createAllocaInst(varType, ptrReg);
                        }
                        
                        Block* savedBlk = curBlock;
                        enterBlock(funcEntryLabel);
                        insert(allocaInst);
                        enterBlock(savedBlk);
                        name2reg.addSymbol(entry, ptrReg);
                        reg2attr[ptrReg] = attr;
                    }
                }
            }
        }
    }
    // 跳转到cond块
    insert(createBranchInst(condLabel));

    // cond block
    enterBlock(condBlk);
    if (node.cond) {
        apply(*this, *node.cond, m);
        size_t condReg = getMaxReg();
        DataType condTy = convert(node.cond->attr.val.value.type);

        if (condTy != DataType::I1) {
            // PTR类型不能直接转换为I1，应该报错
            if (condTy == DataType::PTR)
            {
                ERROR("Cannot use pointer type in condition at line %d", node.cond->line_num);
            }
            auto conv = createTypeConvertInst(condTy, DataType::I1, condReg);
            for (auto *i : conv) insert(i);
            condReg = getMaxReg();
        }

        insert(createBranchInst(condReg, bodyLabel, endLabel));
    } else {
        insert(createBranchInst(bodyLabel));
    }

    // body
    enterBlock(bodyBlk);
    if (node.body) {
        auto* blockBody = dynamic_cast<FE::AST::BlockStmt*>(node.body);
        if (blockBody && blockBody->stmts) {
            for (auto* stmt : *(blockBody->stmts)) {
                if (!stmt) continue;
                auto* varDeclStmt = dynamic_cast<FE::AST::VarDeclStmt*>(stmt);
                if (varDeclStmt) {
                    if (varDeclStmt->decl) {
                        for (auto* declarator : *(varDeclStmt->decl->decls)) {
                            if (!declarator || !declarator->init) continue;
                            auto* lval = dynamic_cast<FE::AST::LeftValExpr*>(declarator->lval);
                            if (!lval || !lval->entry) continue;
                            
                            FE::Sym::Entry* entry = lval->entry;
                            size_t ptrReg = name2reg.getReg(entry);
                            if (ptrReg == static_cast<size_t>(-1)) continue;
                            
                            DataType varType = convert(varDeclStmt->decl->type);
                            
                            if (auto* init = dynamic_cast<FE::AST::Initializer*>(declarator->init)) {
                                if (init->init_val) {
                                    if (init->init_val->attr.val.isConstexpr) {
                                        auto& val = init->init_val->attr.val.value;
                                        Operand* initVal;
                                        if (val.type == FE::AST::intType || val.type == FE::AST::llType ||
                                            val.type == FE::AST::boolType) {
                                            initVal = getImmeI32Operand(val.getInt());
                                        } else if (val.type == FE::AST::floatType) {
                                            initVal = getImmeF32Operand(val.getFloat());
                                        } else {
                                            ERROR("Unsupported initialization type");
                                        }
                                        StoreInst* storeInst = createStoreInst(varType, initVal, getRegOperand(ptrReg));
                                        insert(storeInst);
                                    } else {
                                        size_t regBefore = getMaxReg();
                                        apply(*this, *(init->init_val), m);
                                        size_t regAfter = getMaxReg();
                                        
                                        if (regAfter > regBefore) {
                                            size_t resultReg = regAfter;
                                            DataType exprType = convert(init->init_val->attr.val.value.type);
                                            if (exprType != varType) {
                                                auto convertInsts = createTypeConvertInst(exprType, varType, resultReg);
                                                for (auto* inst : convertInsts) {
                                                    insert(inst);
                                                }
                                                resultReg = getMaxReg();
                                            }
                                            StoreInst* storeInst = createStoreInst(varType, resultReg, getRegOperand(ptrReg));
                                            insert(storeInst);
                                        } else {
                                            ERROR("Expression did not generate result register");
                                        }
                                    }
                                }
                            }
                        }
                    }
                }
                if (!varDeclStmt) {
                    if (curBlock && curBlock->insts.size() && curBlock->insts.back()->isTerminator() && 
                        !curFunc->isLoopStartBlock(curBlock) && !curFunc->isLoopEndBlock(curBlock)) {
                        Block *nb = createBlock();
                        enterBlock(nb);
                    }
                    apply(*this, *stmt, m);
                }
            }
        } else {
            apply(*this, *node.body, m);
        }
    }

    if (curBlock->insts.empty() || !curBlock->insts.back()->isTerminator())
        insert(createBranchInst(condLabel));

    // end block (for following code)
    enterBlock(endBlk);

    curFunc->loopStartLabel = oldStart;
    curFunc->loopEndLabel   = oldEnd;
}

// ==========================
// IfStmt — FIXED
// ==========================
void ASTCodeGen::visit(FE::AST::IfStmt &node, Module *m) {
    ASSERT(curFunc);

    if (!node.cond) {
        if (node.thenStmt) apply(*this, *node.thenStmt, m);
        return;
    }

    apply(*this, *node.cond, m);
    size_t condReg = getMaxReg();
    DataType condTy = convert(node.cond->attr.val.value.type);

    if (condTy != DataType::I1) {
        // PTR类型不能直接转换为I1，应该报错
        if (condTy == DataType::PTR)
        {
            ERROR("Cannot use pointer type in condition at line %d", node.cond->line_num);
        }
        auto conv = createTypeConvertInst(condTy, DataType::I1, condReg);
        for (auto *i : conv) insert(i);
        condReg = getMaxReg();
    }

    Block *thenBlk = createBlock();
    Block *elseBlk = node.elseStmt ? createBlock() : nullptr;
    Block *endBlk  = createBlock();

    size_t thenL = thenBlk->blockId;
    size_t elseL = elseBlk ? elseBlk->blockId : endBlk->blockId;
    size_t endL  = endBlk->blockId;

    insert(createBranchInst(condReg, thenL, elseL));

    // then
    enterBlock(thenBlk);
    if (node.thenStmt) apply(*this, *node.thenStmt, m);
    if (curBlock->insts.empty() || !curBlock->insts.back()->isTerminator())
        insert(createBranchInst(endL));

    // else
    if (elseBlk) {
        enterBlock(elseBlk);
        if (node.elseStmt) apply(*this, *node.elseStmt, m);
        if (curBlock->insts.empty() || !curBlock->insts.back()->isTerminator())
            insert(createBranchInst(endL));
    }

    // end
    enterBlock(endBlk);
}

// ==========================
// BreakStmt
// ==========================
void ASTCodeGen::visit(FE::AST::BreakStmt &node, Module *m) {
    ASSERT(curFunc);
    if (!curFunc->loopEndLabel)
        ERROR("break outside loop");

    insert(createBranchInst(curFunc->loopEndLabel));
}

// ==========================
// ContinueStmt
// ==========================
void ASTCodeGen::visit(FE::AST::ContinueStmt &node, Module *m) {
    ASSERT(curFunc);
    if (!curFunc->loopStartLabel)
        ERROR("continue outside loop");

    insert(createBranchInst(curFunc->loopStartLabel));
}

// ==========================
// ForStmt — FULL CFG FIXED
// ==========================
void ASTCodeGen::visit(FE::AST::ForStmt &node, Module *m) {
    ASSERT(curFunc);

    Block *initBlk = createBlock();
    Block *condBlk = createBlock();
    Block *bodyBlk = createBlock();
    Block *stepBlk = createBlock();
    Block *endBlk  = createBlock();

    size_t initL = initBlk->blockId;
    size_t condL = condBlk->blockId;
    size_t bodyL = bodyBlk->blockId;
    size_t stepL = stepBlk->blockId;
    size_t endL  = endBlk->blockId;

    size_t oldStart = curFunc->loopStartLabel;
    size_t oldEnd   = curFunc->loopEndLabel;

    curFunc->loopStartLabel = stepL;
    curFunc->loopEndLabel   = endL;

    // jump to init
    if (curBlock->insts.empty() || !curBlock->insts.back()->isTerminator())
        insert(createBranchInst(initL));

    // init
    enterBlock(initBlk);
    if (node.init) apply(*this, *node.init, m);
    insert(createBranchInst(condL));

    // cond
    enterBlock(condBlk);
    if (node.cond) {
        apply(*this, *node.cond, m);
        size_t condReg = getMaxReg();
        DataType condTy = convert(node.cond->attr.val.value.type);

        if (condTy != DataType::I1) {
            // PTR类型不能直接转换为I1，应该报错
            if (condTy == DataType::PTR)
            {
                ERROR("Cannot use pointer type in condition at line %d", node.cond->line_num);
            }
            auto conv = createTypeConvertInst(condTy, DataType::I1, condReg);
            for (auto *i : conv) insert(i);
            condReg = getMaxReg();
        }

        insert(createBranchInst(condReg, bodyL, endL));
    } else {
        insert(createBranchInst(bodyL));
    }

    // body
    enterBlock(bodyBlk);
    if (node.body) apply(*this, *node.body, m);
    if (curBlock->insts.empty() || !curBlock->insts.back()->isTerminator())
        insert(createBranchInst(stepL));

    // step
    enterBlock(stepBlk);
    if (node.step) apply(*this, *node.step, m);
    insert(createBranchInst(condL));

    // end
    enterBlock(endBlk);

    curFunc->loopStartLabel = oldStart;
    curFunc->loopEndLabel   = oldEnd;
}

} // namespace ME
