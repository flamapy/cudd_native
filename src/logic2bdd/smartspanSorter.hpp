//
//  smartspanSorter.h
//  myKconf
//
//  Created by David on 05/06/15.
//  Copyright (c) 2015 david. All rights reserved.
//

#ifndef __myKconf__smartspanSorter__
#define __myKconf__smartspanSorter__

#include <stdio.h>
#include <vector>
#include <map>
#include <string>
#include <sstream>

#include "constraintSorter.hpp"
#include "synExp.hpp"


class smartspanSorter : public constraintSorter {
private:
    // Maps a variable number to a set of variables
    // that can remember the first variable and the expression that does it
    std::unordered_map<int, std::set<std::pair<int, synExp*>>> bff;
    // The first int is a variable whose value is remembered until
    // the level of the second variable when the expression is applied
    // There is a set of such relations
    std::unordered_map<int, std::set<std::pair<int, synExp*>> > remember;
    // The second (span, constraint) is responsible for shortening the span of the first
    std::unordered_map<synExp*, std::vector<std::pair<int, synExp*>>> responsible;
    // ???
    std::unordered_map<synExp*, int> maxSpan, minPos, maxPos, middlePos;
    std::unordered_map<synExp*, int> span;
    std::unordered_set<synExp*> processed;
    
public:

    smartspanSorter(cuddAdapter* a,
                    std::vector<synExp*>& c);
    
    int  getVarNum(synExp* x);
    void computeSmartSpan(synExp* x, const std::vector<int>& myvar2pos);

    void reorderConstraints(std::vector<synExp*>::iterator beg,
                            std::vector<synExp*>::iterator end,
                            bool lastOrder);
    
    std::string giveInfo(synExp* s);
    virtual void thisOneIsProcessed(synExp* exp);
};
#endif /* defined(__myKconf__smartspanSorter__) */
