//
//  eval.cpp
//  myKconf
//
//  Created by david on 15/10/14.
//  Copyright (c) 2014 david. All rights reserved.
//

#include "eval.hpp"
bool deMorgan(synExp*& exp) {
    switch (exp->get_type()) {
        case synExp_Const :  { return false; }
        case synExp_Symbol : { return false; }
        case synExp_Compound :
        {
            synExp* one   = exp->first();
            synExp* two   = exp->second();
            synExp* three = exp->third();
            bool res, res1, res2, res3;
            switch (exp->get_op()) {
                case synNot        : {
                    // De Morgan
                    if (one->isOr()) {
                        exp = makeAnd(makeNot(one->first()->copy_exp()),
                                      makeNot(one->second()->copy_exp()));
                        return true;
                    }
                    if (one->isAnd()) {
                        exp = makeOr(makeNot(one->first()->copy_exp()),
                                      makeNot(one->second()->copy_exp()));
                        return true;
                    }
                    return false;
                }
                case synAnd        :
                case synOr         :
                case synEqual      :
                case synImplies    : {
                    res1 = deMorgan(one);
                    res2 = deMorgan(two);
                    res  = res1 | res2;
                    if (res && !res1)
                        one = one->copy_exp();
                    if (res && !res2)
                        two = two->copy_exp();
                    if (res) {
                        exp = new synCompound(exp->get_op(), one, two);
                        return true;
                    }
                    return false;
                }
                case synIfThenElse : {
                    res1 = deMorgan(one);
                    res2 = deMorgan(two);
                    res3 = deMorgan(three);
                    res  = res1 || res2 || res3;
                    if (res && !res1)
                        one = one->copy_exp();
                    if (res && !res2)
                        two = two->copy_exp();
                    if (res && !res3)
                        three = three->copy_exp();
                    
                    if (res) {
                        exp = new synCompound(exp->get_op(), one, two, three);
                        return true;
                    }
                    return false;
                }
                case synXor: {
                    throw std::logic_error("An XOR cannot happpen here");
                    break;
                }
                case synMux: {
                    throw std::logic_error("A  MUX cannot happpen here");
                    break;
                }
            }
        }
        case synExp_String  :
        case synExp_XOR     :
        case synExp_MUX     :
        case synExp_Unknown :
        case synExp_Comment :
        case synExp_Macro   : {
            return false;
        }
    }
    return false;
}

void TableExp::showTable() {
    for(auto p : tab)
        std::cout << std::setw(20) << p.first
                  << " (" << (void*) p.first << ") = "
        << p.second.first << " refs " << p.second.second << std::endl;
}

int  TableExp::refs(synExp* s) {
    tabType::iterator it = tab.find(s);
    if (it != tab.end())
        return it->second.first;
    return 0;
}

void TableExp::add(synExp* exp) {
    //std::cerr << "adding " << std::setw(50) << exp << " to table " << std::endl;
    if (exp == synTrue)
        return;
    tabType::iterator it = tab.find(exp);
    
    if (it != tab.end()) {
        tab[exp] = std::pair<int, synExp*>(it->second.first+1, it->second.second);
        return;
    }
    
    tab[exp] = std::pair<int, synExp*>(1, synTrue);
    
    if (exp->isNot()) {
        tab[exp->first()] = std::pair<int, synExp*>(1, synFalse);
    }
    if (exp->isAnd()) {
        add(exp->first());
        add(exp->second());
    }
    if (exp->isLiteral()) {
        if (exp->isSymbol()) {
            for(auto x : VariableTable::getPositive(exp->getSymbol()))
                add(x);
            for(auto y : VariableTable::getIncompatible(exp->getSymbol()))
                add(y);
        }
        else
            for(auto x : VariableTable::getNegative(exp->first()->getSymbol()))
                add(x);
    }
}
void TableExp::del(synExp* exp) {
    //std::cerr << "deleting " << std::setw(50) << exp << " from table " << std::endl;
    if (exp == synTrue)
        return;
    tabType::iterator it = tab.find(exp);
    if (it == tab.end()) {
        return;
    }
    if (it->second.first == 1)
        tab.erase(exp);
    else
        tab[exp] = std::pair<int, synExp*>(it->second.first-1,
                                           it->second.second);
    
    if (exp->isNot()) {
        tab.erase(exp->first());
    }
    if (exp->isAnd()) {
        del(exp->first());
        del(exp->second());
    }
    if (exp->isLiteral()) {
        if (exp->isSymbol()) {
            for(auto x : VariableTable::getPositive(exp->getSymbol()))
                del(x);
            for(auto y : VariableTable::getIncompatible(exp->getSymbol()))
                del(y);
        }
        else
            for(auto x : VariableTable::getNegative(exp->first()->getSymbol()))
                del(x);
    }
}

synExp* TableExp::find(synExp* s) {
    if (s == synTrue) return NULL;
    for(auto& p : tab)
        if (equal(s, p.first))
            return p.second.second;
    if (s->isLiteral()) {
        std::string var;
        bool negated = false;
        if (s->isSymbol())
            var = s->getSymbol();
        else {
            var = s->first()->getSymbol();
            negated = true;
        }
        
        synExp* val = VariableTable::getValue(var);
        if (val != NULL && val->isConst()) {
            if (!negated)
                return val;
            else
                return makeNot(val->copy_exp());
        }
        
    }
    return NULL;
}

bool eval_recur(synExp*& exp, TableExp& tab) {
#ifdef _DEBUG_
    std::cout << "eval recur " << (void*) exp << ", " << exp << std::endl;
#endif
    synExp* tabres = tab.find(exp);
    if (tabres != NULL) {
            exp = tabres;
            return true;
        }
    if (exp == NULL) {
        return false;
    }
    switch (exp->get_type()) {
        case synExp_Const :  { return false; }
        case synExp_Symbol : {
            std::string theSymbol   = exp->getSymbol();
            synExp*     value       = VariableTable::getValue(theSymbol);
            if (value == NULL) {
                std::ostringstream ost;
                ost << "WARNING: Symbol " << theSymbol << " not found in variable table" << std::endl;
                //throw std::logic_error(ost.str());
            }
            else if (!equal(value, exp)) {
                std::ostringstream ost;
                ost   << "Symbol " << exp << " different from table value "
                            << value << std::endl;
                throw std::logic_error(ost.str());
                //exp = value->copy_exp();
                //return true;
            }
            return false;
            
        }
        case synExp_Compound :
        {
            synExp* one   = exp->first();
            synExp* two   = exp->second();
            synExp* three = exp->third();
            bool res1, res2, res3;
            bool res = false;
            switch (exp->get_op()) {
                case synNot        : {
                    // De Morgan
                    //if (exp->first()->isOr()) {
                    //    exp = makeAnd(makeNot(exp->first()->first()->copy_exp()),
                    //                  makeNot(exp->first()->second()->copy_exp()));
                    //    return true;
                    //}
                    //if (exp->first()->isAnd()) {
                    //    exp = makeOr(makeNot(exp->first()->first()->copy_exp()),
                    //                  makeNot(exp->first()->second()->copy_exp()));
                    //    return true;
                    //}
                    if (eval_recur(one, tab)) {
                        exp = makeNot(one);
                        return true;
                    }
                    return false;
                }
                case synAnd        : {
                    // We need this to be a vector to get
                    // consistent results, i.e., the same
                    // formula every time, instead of
                    // a variation
                    std::vector<synExp*> ss, newSS, set, otherSet;
                    synExp::flattenAnd(exp->copy_exp(), ss);
                    for(auto x : ss) {
                        //std::cerr << x << std::endl;
                        if (x->isLiteral() && tab.find(x) == NULL) {
                            set.push_back(x);
                            // We temporarily assume it is true
                            tab.add(x);
                        }
                    }
                    for(auto x: ss) {
                        // We check the rest of the formula
                        if (std::find(set.begin(), set.end(), x) == set.end()) {
                            synExp* oldX = x;
                            //std::cerr << x << std::endl;
                            if (eval_recur(x, tab)) {
                                res = true;
                                oldX->destroy();
                            }
                            //std::cerr << x << std::endl;
                            otherSet.push_back(x);
                            tab.add(x);
                            newSS.push_back(x);
                        }
                    }
                    for(auto x: otherSet)
                            tab.del(x);
                    
                    for(auto s : set) {
                        tab.del(s);
                        synExp* oldS = s;
                        if (eval_recur(s, tab)) {
                            res = true;
                            oldS->destroy();
                        }
                        newSS.push_back(s);
                    }
                    if (res) {
                        exp = synTrue;
                        for(auto x: newSS)
                            exp = makeAnd(exp, x);
                        
                        return res;
                    }
                    for(auto x : newSS)
                        x->destroy();
                    
                    return res;
                }
                case synOr         : {
                    // Do not use unordered set, so results
                    // are always the same
                    std::vector<synExp*> ss, negSet, otherSet, newSS;
                    synExp::flattenOr(exp->copy_exp(), ss);
                    std::unordered_map<synExp*, synExp*> toNeg;
                    for(auto x : ss) {
                        if (x->isLiteral() && tab.find(x) == NULL) {
                            synExp* neg = makeNot(x->copy_exp());
                            // Save it to delete it later
                            toNeg[x] = neg;
                            tab.add(neg);
                        }
                    }
                    for(auto x: ss) {
                        if (toNeg.find(x) == toNeg.end()) {
                            synExp* oldX = x;
                            if (eval_recur(x, tab)) {
                                res = true;
                                oldX->destroy();
                            }
                            synExp* newX = makeNot(x->copy_exp());
                            otherSet.push_back(newX);
                            tab.add(newX);
                            newSS.push_back(x);
                        }
                    }
                    for(auto newX: otherSet) {
                            tab.del(newX);
                            newX->destroy();
                    }
                    for(auto x : ss)
                        if (toNeg.find(x) != toNeg.end()) {
                            tab.del(toNeg[x]);
                            toNeg[x]->destroy();
                            synExp* copy = x;
                            if (eval_recur(copy, tab)) {
                                res = true;
                                x->destroy();
                            }
                            newSS.push_back(copy);
                        }
                    
                    if (res) {
                        exp = synFalse;
                        for(auto x: newSS)
                            exp = makeOr(exp, x);
                        
                        return res;
                    }
                    for(auto x : newSS)
                        x->destroy();
                    
                    return res;

                }
                case synEqual      : {
                    res1 = eval_recur(one, tab);
                    res2 = eval_recur(two, tab);
                    res = res1 | res2;
                    // If one did not change, it has to be copied
                    // so that the original expression can be
                    // safely destroyed later
                    if (res && !res1)  one = one->copy_exp();
                    if (res && !res2)  two = two->copy_exp();
                    if (res)           exp = makeEqual(one, two, true);
                    
                    return res;
                }
                case synImplies    : {
                    res1 = eval_recur(one, tab);
                    tab.add(exp->first());
                    res2 = eval_recur(two, tab);
                    tab.del(exp->first());
                    
                    res = res1 | res2;
                    if (res && !res1)  one = one->copy_exp();
                    if (res && !res2)  two = two->copy_exp();
                    if (res)           exp = makeImplies(one, two);
                    return res;
                }
                case synIfThenElse : {
                    synExp *toDestroy = makeNot(one->copy_exp());
                    res1 = eval_recur(one, tab);
                    tab.add(exp->first());
                    res2 = eval_recur(two, tab);
                    tab.del(exp->first());
                    tab.add(toDestroy);
                    res3 = eval_recur(three, tab);
                    tab.del(toDestroy);
                    res = res1 | res2 | res3;
                    
                    if (res && !res2)  two   = two->copy_exp();
                    if (res && !res3)  three = three->copy_exp();
                    if (res && !res1)  one   = one->copy_exp();
                    toDestroy->destroy();
                    
                    if (two == synTrue) {
                        exp = makeImplies(makeNot(one),
                                          three);
                        res = true;
                    }
                    else {
                        if (res)
                            exp = makeIfThenElse(one,
                                             two,
                                             three,
                                             true);
                    }
                    return res;
                }
                case synXor: {
                    throw std::logic_error("An XOR cannot happpen here");
                    break;
                }
                case synMux: {
                    throw std::logic_error("A  MUX cannot happpen here");
                    break;
                }
            }
        }
        case synExp_String : { return false; }
            
        case synExp_XOR : {
            bool res = false;
            std::vector<synExp*> evaluated, newParms;
            for(synExp* s :exp->get_parms()) {
                if (eval_recur(s,tab)) {
                    res = true;
                }
                evaluated.push_back(s);
            }
            int counter = 0;
            for(synExp* ev : evaluated) {
                if (ev == synTrue) {
                    counter++;
                    res = true;
                }
                else
                    if (ev != synFalse) {
                        newParms.push_back(ev->copy_exp());
                    }
            }
            if (counter > 1) {
                exp = synFalse;
                return true;
            }
            if (counter == 1) {
                exp = synTrue;
                for(synExp* ev : newParms) {
                    if (ev != synTrue) {
                        exp = makeAnd(exp, makeNot(ev));
                    }
                }
                return true;
            }
            if (newParms.size() == 1) {
                exp = newParms[0];
                return true;
            }
            // If all are false, it is not possible that exactly one is true
            if (newParms.empty()) {
                exp = synFalse;
                return true;
            }
            if (res)
                exp = new synXOR(newParms);
            
            return res;
        }
        case synExp_MUX : {
            bool res = false;
            std::vector<synExp*> evaluated, newParms;
            for(synExp* s :exp->get_parms()) {
                if (eval_recur(s,tab)) {
                    res = true;
                }
                evaluated.push_back(s);
            }
            int counter = 0;
            for(synExp* ev : evaluated) {
                if (ev == synTrue) {
                    counter++;
                    res = true;
                }
                else
                    if (ev != synFalse) {
                        newParms.push_back(ev->copy_exp());
                    }
            }
            if (counter > 1) {
                exp = synFalse;
                return true;
            }
            if (counter == 1) {
                exp = synTrue;
                for(synExp* ev : newParms) {
                    if (ev != synTrue) {
                        exp = makeAnd(exp, makeNot(ev));
                    }
                }
                return true;
            }
            if (newParms.size() == 1) {
                exp = synTrue;
                return true;
            }
            if (evaluated.size() == 0) {
                exp = synTrue;
                return true;
            }
            if (res) {
                if (newParms.size() == 2)
                    exp = makeOr(makeNot(newParms[0]), makeNot(newParms[1]));
                else
                    exp = new synMUX(newParms);
            }
            
            return res;
        }
        case synExp_Unknown : break;
        case synExp_Comment : break;
        case synExp_Macro   : break;
    }
    return false;
}

synExp* eval(synExp* exp) {
    TableExp tab;
    // Repeat while anything changes
    synExp *old = exp;
    while (eval_recur(exp, tab)) {
        old->destroy();
        old = exp;
    }
    if (deMorgan(exp)) {
        old->destroy();
    }
        
    return exp;
}

