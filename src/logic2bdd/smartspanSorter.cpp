//
//  smartspanSorter.cpp
//  myKconf
//
//  Created by David on 05/06/15.
//  Copyright (c) 2015 david. All rights reserved.
//

#include "smartspanSorter.hpp"

struct {
bool operator()(const synExp *a, const synExp *b) {
    int c = a->getMax();
    int d = b->getMax();
    int x = c - a->getMin();
    int y = d - b->getMin();

    if ( x != y )
        return x < y;
    else
        if (c != d)
        return c > d;
    else // Lexicographic ordering. To ensure consistency across platforms
        return ((synExp*)a)->print() < ((synExp*)b)->print();
   }
} customLess;

int smartspanSorter::getVarNum(synExp* x) {
    if (x->isSymbol())
        return adapter->getVarIndex(x->getSymbol());
    
    return adapter->getVarIndex(x->first()->getSymbol());
}
 smartspanSorter::smartspanSorter(cuddAdapter* a,
                    std::vector<synExp*>& c) : constraintSorter(a, c) {
        for(auto s : c)
	   for(auto v1 : s->giveSymbols())
		for(auto v2 : s->giveSymbols())
		   if (v1 != v2) {
			bff[adapter->getVarIndex(v1)].insert(std::pair<int, synExp*>(adapter->getVarIndex(v2), s));
                   }
 }

// Fills the responsible variable
void smartspanSorter::computeSmartSpan(synExp* x,
                                       const std::vector<int>& myvar2pos) {
    // This works after x->computeMaxMin() has been called
    unsigned int min    = minPos[x];
    unsigned int max    = maxPos[x];
    unsigned int middle = middlePos[x];
    
    
    unsigned int firstVar = adapter->pos2var()[min];
    
    // firstVar is now the index of the lowest variable in the expression according to the ordering
    // Middle   is position of the second  lowest variable in the expression according to the ordering
    // The firstVar will be remembered until the level of middle after the expression is applied
#ifdef _DEBUG_
    std::cout << "Compute smartspan of " << x << std::endl;
    std::cout << x << ", firstVar " << firstVar << ", pos " << min << " middle " << middle << " max " << max << std::endl;
#endif
    int rem = -1;
    if (remember.find(firstVar) != remember.end()) {
            for(auto p : remember[firstVar])
                if (p.second != x) {
                    if (p.first > min) {
                        if (p.first < middle) {
                            if (p.first > rem)
                                rem = p.first;
#ifdef _DEBUG_
                            std::cout << x << ": min " << min << ", max " << max << ". " << firstVar << " is remembered by " << p.second << " until " << p.first << std::endl;
#endif
                            responsible[x].push_back(std::pair<int, synExp*> (max - p.first, p.second));
                            //span[x] = max - p.first;
                        }
                        else { //p.first >= middle
#ifdef _DEBUG_
                            std::cout << x << ": min " << min << ", max " << max << ". " << firstVar << " is remembered by " << p.second << " until " << middle << std::endl;
#endif
                            rem = middle;
                            responsible[x].push_back(std::pair<int, synExp*> (max - middle, p.second));
                            //span[x] = max - middle;
                        }
                    }
                }
        }
    //}
}

void smartspanSorter::reorderConstraints(std::vector<synExp*>::iterator beg,
                        std::vector<synExp*>::iterator end,
                        bool lastOrder) {
    if (lastOrder) {
        const std::vector<int>& myvar2pos = adapter->var2pos();
        for(std::vector<synExp*>::iterator t = beg; t != end; t++) {
            if ((*t)->giveSymbols().size() > 0) {
                unsigned int min    = std::numeric_limits<unsigned int>::max();
                unsigned int max    = std::numeric_limits<unsigned int>::min();
                for(auto& s : (*t)->giveSymbols()) {
                    unsigned int pos = myvar2pos[adapter->getVarIndex(s)];
                    if (pos > max)
                        max = pos;
                    if (pos < min)
                        min = pos;
                }
                (*t)->setMax(max);
                (*t)->setMin(min);
                unsigned int middle = max;
                for(auto& s : (*t)->giveSymbols()) {
                    unsigned int pos = myvar2pos[adapter->getVarIndex(s)];
                    if (pos > min && pos < middle)
                        middle = pos;
                }
                minPos[(*t)]    = min;
                middlePos[(*t)] = middle;
                maxPos[(*t)]    = max;
            }
            else {
                minPos[(*t)]    = 0;
                middlePos[(*t)] = 0;
                maxPos[(*t)]    = 0;
                (*t)->setMax(0);
                (*t)->setMin(0);
            }
        }
        
        remember.clear();
        // Fill remember for this ordering
        for(auto p : bff) {
            // p.first is the first variable, p.second set of pair variable and expression
            for(auto v : p.second) {
                if (myvar2pos[p.first] == minPos[v.second] &&
                    myvar2pos[v.first] == middlePos[v.second])
                    remember[p.first].insert(std::pair<int, synExp*>(myvar2pos[v.first], v.second));
#ifdef _DEBUG_
                std::cout << "remember " << p.first << ", " << adapter->getVarName(p.first)
                          << " insert pos " << myvar2pos[v.first] << ", resp " << v.second << std::endl;
#endif
            }
        }
        responsible.clear();
        span.clear();
        // Now that we have the order, we perform some operations on the expressions
        for(std::vector<synExp*>::iterator t = beg; t != end; t++) {
            span[(*t)] = (*t)->getMax() - (*t)->getMin();
#ifdef _DEBUG_
            std::cout << "exp " << (*t) << ", getMax is " << (*t)->getMax()
                      << " getMin is " << (*t)->getMin()
                      << " span is " << span[(*t)] << std::endl;
#endif
            // This fills the responsible variable
            computeSmartSpan(*t, myvar2pos);
#ifdef _DEBUG_
    std::cout << "Smart span of " << *t << ", is " << span[(*t)]
              << ", max is " << maxPos[(*t)] << " and min is " << minPos[(*t)] << std::endl;
    
#endif
            (*t)->setSmartSpan(span[(*t)]);
        }
        // Standard minspan sorting
        std::sort(beg, end, customLess);
        // Now we go and pull up the expressions where the smartSpan is less than the span
        // but only after the expression that helped remembering
        int globalMax = -1;
        for(std::vector<synExp*>::iterator it = beg; it != end; it++) {
            std::vector<synExp*>::iterator newIt = it;
            std::vector<synExp*>::iterator oldIt = it;
            synExp* exp = (*it);
#ifdef _DEBUG_
            std::cout << "Floating expression is " << exp << " in position " << (it - beg) << std::endl;
#endif
                //std::cout << "P1. pos " << oldIt - beg << ", exp is " << exp << ", pos " << it-beg << ", span " << span[exp] << ", smartspan " << exp->getSmartSpan() << " responsibles " << responsible[exp].size() <<  std::endl;
            
            // If the smartspan is less than the span
            for(auto p : responsible[exp]) {
                synExp* theResponsible = p.second;
                // We have to make sure that the responsible still goes before exp
                bool found = false;
                // Compare with newIt, not it because exp may have floated too much
                for(std::vector<synExp*>::iterator x = beg; (x != newIt) && !found; x++)
                    if ((*x) == theResponsible) {
                        found = true;
#ifdef _DEBUG_
                        std::cout << "Responsible is " << theResponsible << ", " << (void*) theResponsible
                            << ", found in " << x - beg << std::endl;
#endif
                    }
                
                if (found) { //          ||
                      // MUX or XOR
                     //(p.second == NULL))) {
#ifdef _DEBUG_
                    std::cout << "constraint pos " << newIt - beg << ", responsible "
                              << theResponsible << ", possible smartspan " << p.first << std::endl;
                    std::cout << "responsible processed "
                              << (processed.find(theResponsible) != processed.end()) << std::endl;
                    std::cout << "maxSpan of " << (*(newIt-1)) << " is " << maxSpan[(*(newIt-1))]
                              << " p.first " << p.first << std::endl;
#endif
                    // While we have not reached the beginning
                    // or the responsible and the maxSpan of the previous constraint is bigger than
                    // the remembered span... we pull it up one position
                    while (newIt != beg &&
                           ((*(newIt-1)) != theResponsible) &&
                           maxSpan[(*(newIt-1))] > p.first) {
#ifdef _DEBUG_
                        std::cout << "newIt - 1 " << (*(newIt-1)) << ", " << (void*)  ((*(newIt-1)))
                        << " responsible " << (void*) theResponsible << std::endl;
#endif
                        std::vector<synExp*>::iterator temp = newIt;
                        newIt--;
#ifdef _DEBUG_
                        std::cout << "Moving " << exp << " up to " << newIt - beg << ", changing with " << (*newIt) << ", " << (void*) (*newIt) << ", resp " << (void*) theResponsible << std::endl;
#endif
                        (*temp) = (*newIt);
                    }
                    if (oldIt != newIt) {
                        //std::cout << "new pos " << (newIt -beg) << ", because of " << p.second << ", new smartspan " << p.first << std::endl;
                        exp->setSmartSpan(p.first);
                        if (maxSpan[(*newIt)] > p.first)
                            maxSpan[exp] = maxSpan[(*newIt)];
                        else
                            maxSpan[exp] = p.first;
                        (*newIt) = exp;
                        oldIt = newIt;
                        //break;
                    }
                    else
                        if (*(newIt-1) == theResponsible) {
                            exp->setSmartSpan(p.first);
                            maxSpan[exp] = maxSpan[*(newIt-1)];
                        }
                }
            }
            // globalMax is the maximum span seen so far...
            if (it == beg) { // No movement
                exp->setSmartSpan(span[exp]);
                maxSpan[exp] = exp->getSmartSpan();
                globalMax = maxSpan[exp];
            }
            else
                if (exp->getSmartSpan() > globalMax) {
                    maxSpan[exp] = exp->getSmartSpan();
                    globalMax = maxSpan[exp];
                }
                else
                    maxSpan[exp] = globalMax;
        }
#ifdef _DEBUG_
    for(std::vector<synExp*>::iterator it = beg; it != end; it++)
        std::cout << "Expresion number " << it - beg << ":" << (*it) << std::endl;
#endif
    }

}


std::string smartspanSorter::giveInfo(synExp* s) {
    std::ostringstream ost;
    ost << "[" << std::setw(5) << s->getSmartSpan();
    ost << " " << std::setw(4) << adapter->getNumComponents();
    ost << " " << std::setw(4) << adapter->getMaxComponent();
    ost << "]";
    return ost.str();
}

void smartspanSorter::thisOneIsProcessed(synExp* exp) {
    processed.insert(exp);
}
