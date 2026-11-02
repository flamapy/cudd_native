//
//  minspanSorter.h
//  myKconf
//
//  Created by David on 05/06/15.
//  Copyright (c) 2015 david. All rights reserved.
//

#ifndef __myKconf__minspanSorter__
#define __myKconf__minspanSorter__

#include <stdio.h>
#include <vector>
#include <map>
#include <string>
#include <sstream>

#include "constraintSorter.hpp"
#include "synExp.hpp"

class minspanSorter : public constraintSorter {
    
public:
    
    minspanSorter(cuddAdapter* a,
                  std::vector<synExp*>& c) : constraintSorter(a, c) { };
    
    struct {
    bool operator()(const synExp *a, const synExp *b) {
        //std::cout << "a " << (synExp*) a << " b " << (synExp*) b << std::endl;
       // return a->getMax() - a->getMin() < b->getMax() - b->getMin();
        int c = a->getMax();
        int d = b->getMax();
        int x = c - a->getMin();
        int y = d - b->getMin();

        if ( x != y ) {
            //std::cout << "P1 x " << x << ", y " << y << "= " << (x < y) << std::endl;
            return x < y;
        }
        else
            if (c != d) {
                //std::cout << "P2 c " << c << ", d" << d << "= " << (c > d) << std::endl;
                return c > d;
            }
        else // Lexicographic ordering. To ensure consistency across platforms
            //std::cout << "1 a " << (synExp*) a << " b " << (synExp*) b << std::endl;
            //std::cout << "2 a " << a->print() << " b " << b->print() << std::endl;
            //std::cout << "P3 " << (a->print() < b->print()) << std::endl;
            return ((synExp*)a)->print() < ((synExp*)b)->print();
      }
    } customLess;
    
    void reorderConstraints(std::vector<synExp*>::iterator beg,
                            std::vector<synExp*>::iterator end,
                            bool lastOrder) {
        if (lastOrder) {
            // Now that we have the order, we perform some operations on the expressions
            const std::vector<int>& myVar2pos = adapter->var2pos();
            for(std::vector<synExp*>::iterator t = beg; t != end; t++) {
                (*t)->computeMaxMin(myVar2pos);
            }
            std::sort(beg, end, customLess);
        }
    }

    
    std::string giveInfo(synExp* s) {
        std::ostringstream ost;
        ost << "[" << std::setw(5) <<  s->getMax() - s->getMin();
        ost << " " << std::setw(4) << adapter->getNumComponents();
        ost << " " << std::setw(4) << adapter->getMaxComponent();
        ost << "]";
        return ost.str();
    }
  protected:
  int counter;
};
#endif /* defined(__myKconf__minspanSorter__) */
