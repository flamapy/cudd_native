// $Id: Tansform.cc 39 2008-08-03 10:07:15Z tb $
/** \file Tansform.cc Implementation of the kconf::Tansform class. */

#include <fstream>
#include "l2bError.hpp"
#include <sstream>

#include "Transform.hpp"


Transform::Transform() {}


void    Transform::readVars(std::string varFile) {
    // We read the variables in order
    std::ifstream vf(varFile.c_str());
    if (!vf.good()) {
        //throw std::invalid_argument("Couldn't open file "+varFile);
        std::cout << "Couldn't open file " << varFile << std::endl;
        L2B_FAIL();
    }
    std::string temp;
    while (vf >> temp)
        variables.push_back(temp);
}

void    Transform::setVariables(const std::vector<std::string>& vars) {
    variables = vars;
}

void    Transform::readExpString(const std::string& expressions) {
    kconf::synExpDriver driver;
    driver.parse_string(expressions);
    expList  = driver.getConstraints();
    for(int x = 0; x < variables.size(); x++) {
        var2pos.push_back(x);
        pos2var.push_back(x);
        varMap[variables.at(x)] = x;
    }
}

void    Transform::readExp(std::string expFile) {
    // We parse the expression file
    kconf::synExpDriver driver;
    driver.parse_file(expFile);
    expList  = driver.getConstraints();
    std::cout << "Read " << expList.size() << " expressions" << std::endl;
    // We initialize the order and the inverse mapping
    for(int x = 0; x < variables.size(); x++) {
        var2pos.push_back(x);
        pos2var.push_back(x);
        varMap[variables.at(x)] = x;
    }
    
}

void Transform::checkErrors() {
    if (expList.size() == 0) return;
    for(int x = 0; x < var2pos.size(); x++) {
        if (var2pos[pos2var[x]] != x) {
            std::cout << "Type 1 error x " << x
            << " pos2var[" << x << "] " << pos2var[x]
            << " var2pos[" << pos2var[x] << "] " << var2pos[pos2var[x]] << std::endl;
            L2B_FAIL();
        }
        if (pos2var[var2pos[x]] != x) {
            std::cout << "Type 2 error x " << x << std::endl;
            L2B_FAIL();
        }
    }
    int min = std::numeric_limits<int>::max();
    int max = -1;
    for(int p : var2pos) {
        if (p < min) min = p;
        if (p > max) max = p;
    }
    if (min != 0 || max != variables.size()-1) {
        std::ostringstream ost;
        ost << "1 Error in treatVarSAndConstraints. min is " << min
                << " and max is " << max << std::endl;
        throw std::logic_error(ost.str());
    }
    
    min = std::numeric_limits<int>::max();
    max = -1;
    for(int p : var2pos) {
        if (p < min) min = p;
        if (p > max) max = p;
    }
    if (min != 0 || max != variables.size()-1) {
        std::cout << "2 Error in treatVarSAndConstraints. min is " << min << " and max is " << max << std::endl;
        L2B_FAIL();
    }
    
}
void Transform::minimalTreatment() {
    //std::cout << "There are " << expList.size() << " expressions " << std::endl;
    if (simplify) {
        addSymbols2Table(variables);
        expList = simplifyConstraints(expList);
        std::cout << "And now there are " << expList.size() << " expressions " << std::endl;
    }
    int counter = 0;
    for(const std::string& s : variables)
        varMap[s] = counter++;
      
    // We start with the identity order
    pos2var.resize(variables.size());
    var2pos.resize(variables.size());
    for(int x = 0; x < variables.size(); x++) {
        pos2var[x] = x;
        var2pos[x] = x;
    }
    
    // We create numeric indices for the constraints
    for(synExp* s: expList)
        if (s != synTrue)
            s->computeIndices(varMap);
}
// Simplify constraints and reorder according to components
void Transform::treatVarsAndConstraints() {
    minimalTreatment();
    if (!fast) {
        computeComponents();
        checkErrors();
        
        // variables is the inverse of varMap, it does no longer indicate ordering.
        // This vector DOES indicate variable ordering.
        var2pos.clear();
        var2pos.resize(variables.size());
        if (varOrderFile != "") {
            std::ifstream of(varOrderFile.c_str());
            if (!of.good()) {
                throw std::invalid_argument("Couldn't open file "+varOrderFile);
            }
            std::string temp;
            while (of >> temp)
                ordering.push_back(temp);
        }
        else
            ordering = variables;
        
        int c = 0;
        for(int var : pos2var) {
            var2pos[var] = c++;
        }
        
        for(synExp* s: expList) {
            if (s != synTrue) {
                s->computeIndices(varMap);
            }
        }
        delete pcomp;
    }
}

void Transform::computeComponents() {
    if (static_components) {
        pcomp = new MultiComponents(var2pos, pos2var);
        for(synExp* s : expList) {
            pcomp->join(s, false);
        }
        
        pcomp->reorder();
        pcomp->checkLengths();
        int biggest = -1;
        for(std::pair<int, int> p : pcomp->listComponents())
            if (p.second > biggest)
                biggest = p.second;
        
        std::cout << pcomp->getNumComponents() << " components. Biggest "
        << biggest << " number of variables " << pos2var.size() << std::endl;
        
        pos2var = pcomp->getOrder();
        var2pos.clear();
        var2pos.resize(variables.size());
        int c = 0;
        for(auto var: pos2var)
            var2pos[var] = c++;
        
    }
    else
        pcomp = new OneComponent(var2pos, pos2var);
}

constraintSorter* Transform::newCnstOrder(const std::string& s,
                                          std::vector<synExp*>& exp) {
    constraintSorter* sorter = NULL;
    if (s == "minimax")
        sorter = new minmaxSorter(adapter, exp);
    else
        if (s == "minspan")
            sorter = new minspanSorter(adapter, exp);
        else if (s == "remember")
            sorter = new RememberSorter(adapter, exp);
        else if (s == "smartspan")
            sorter = new smartspanSorter(adapter, exp);
        else if (s == "none")
            sorter = new nullSorter(adapter, expList);
        else if (s != "none") {
            std::cout << "Unknown constraint sorter " << s << std::endl;
            L2B_FAIL();
        }
    return sorter;
}

void Transform::buildBDD() {
    setUpAdapter(verbose);
    constraintSorter* cs = newCnstOrder(constReorder, expList);
    myBuilder.setConstraintSorter(cs);
    configureBuilder(myBuilder);
    myBuilder.setConsList(expList);
    myBuilder.build();
    adapter->saveBDD(base, suffix);
    delete adapter;
};

std::string Transform::buildBDDToString() {
    setUpAdapter(verbose);
    constraintSorter* cs = newCnstOrder(constReorder, expList);
    myBuilder.setConstraintSorter(cs);
    configureBuilder(myBuilder);
    myBuilder.setConsList(expList);
    std::string result;
    try {
        myBuilder.build();
        result = adapter->saveBDDToString(suffix == "" ? "logic2bdd" : suffix);
    }
    catch (...) {
        delete adapter;
        adapter = NULL;
        throw;
    }
    delete adapter;
    adapter = NULL;
    return result;
}

void Transform::setFileNames() {
    if (!writeFiles) {
        varfilename = statsfile = tempBDDName = "";
        appliedExpFilename = unappliedExpFilename = "";
        return;
    }
    if (suffix == "") {
        varfilename          = base + ".reorder";
        statsfile            = base + ".data";
        tempBDDName          = base + ".temp";
        appliedExpFilename   = base + ".applied";
        unappliedExpFilename = base + ".unapplied";
    }
    else {
        varfilename          = base + "-" + suffix + ".reorder";
        statsfile            = base + "_" + suffix + ".data";
        tempBDDName          = base + "-" + suffix + ".temp";
        appliedExpFilename   = base + "-" + suffix + ".applied";
        unappliedExpFilename = base + "-" + suffix + ".unapplied";
    }
}

void Transform::prepareContinueBuilding() {
    std::cout << "Reading BDD... " << contBDD;
    adapter->readBDD(contBDD, "");
    std::cout << " done. " << adapter->nodecount()
                << " nodes. " << std::endl;
    std::cout << "numvars " << adapter->getNumVars() << std::endl;
    std::cout << "var2pos size " << var2pos.size() << std::endl;
    for(std::string var : variables) {
        try {
            adapter->getVarIndex(var);
        }
        catch (std::out_of_range e) {
            adapter->newVar(var);
            std::cout << "Adding variable " << std::setw(80) << var << "with index " << adapter->getVarIndex(var) << " to position " << adapter->getNumVars() - 1 << std::endl;
            int pos = adapter->getNumVars() - 1;
            int ind = adapter->getVarIndex(var);
            var2pos[ind] = pos;
            pos2var[pos] = ind;
            varMap[var] = ind;
        }
    }
    adapter->changeOrder(pos2var);
    // Recompute numeric indices for the constraints
    for(synExp* s: expList)
        if (s != synTrue)
            s->computeIndices(varMap);
}

void Transform::setUpAdapter(bool xverbose) {
    verbose = xverbose;
    setFileNames();
    adapter = new cuddAdapter(maxMemory, cacheMultiplier);
    if (dynamic_components)
        adapter->useComponents(var2pos, pos2var);
    else
        adapter->changeOrder(pos2var);

    if (contBDD != "") {
        prepareContinueBuilding();
    }
    else {
        for(std::string var : variables)
            adapter->newVar(var);
        if (blockFile != "")
            adapter->setBlocks(blockFile);
        // Now apply the ordering that was computed before...
        adapter->shuffle(ordering);
    }
        
    adapter->checkOrder();
    synExp::numVars(variables.size());
}

void Transform::configureBuilder(bddBuilder& b) {
    if (!verbose)
        b.setVerboseOff();
    b.setRaw(raw);
    b.setAdapter(adapter);
    b.setVarFileName(varfilename);
    b.setStatsFileName(statsfile);
    
    if (reorder)
        b.setReorderMethod(reorderMethod);
    b.setReorder(reorder);
    b.setReorderInterval(reorderInterval);
    b.setMinNodes(minNodes);
    b.setLineLength(lineLength);
    b.setMaxNodes(maxNodes);
    b.setMinConstraint(minConstraint);
    b.setReorderEvery(reorderEvery);
    b.setTempBDDName(tempBDDName);
    b.setAppliedExpFilename(appliedExpFilename);
    b.setUnappliedExpFileName(unappliedExpFilename);
    b.setInflation(inflation);
    b.setStopNodes(stopNodes);
    b.setUndo(doUndo);
}
void   Transform::addToForest(std::vector<synExp*>& exps,
                              std::string& varname,
                              int c) {
    if (exps.empty()) {
        std::ostringstream ost;
        ost << "Expressions empty for symbol " << varname << std::endl;
        throw std::logic_error(ost.str());
    }

    std::cout   << "Build tree for variable " << std::setw(60) << std::left << varname
                << " (" << c << ") with " << std::setw(5) << exps.size() << " expressions "
                << std::endl;

    myBuilder.setConsList(exps);
    constraintSorter* cs = newCnstOrder(constReorder, exps);
    myBuilder.setConstraintSorter(cs);
    myBuilder.setFunctionName(varname);
    myBuilder.build();
}

void Transform::buildManyBDDs() {
    std::string varname;
    std::vector<synExp*> vec;
    static_components  = false;
    simplify           = false;
    dynamic_components = true;
    minNodes           = 100000;
    fast               = true;
    setUpAdapter(verbose);
    configureBuilder(myBuilder);
    myBuilder.setReorder(false);

    bool firstTime = true;
    int c = 0;
    reorder = false;
    // Build a list of orderings of first output variables
    std::vector<int> firstOut;
    for(auto e : expList)
        if (e->isComment())
            firstOut.push_back(adapter->posOfVar(adapter->getVarIndex(e->getComment())));
    firstOut.push_back(adapter->getNumVars());
    // Now build
    int counter = -1;
    int nextPos = firstOut[counter+1];
    for(auto e : expList) {
        if (e->isComment()) {
            if (firstTime) {
                varname = e->getComment();
            }
            else {
                addToForest(vec, varname, c++);
                vec.clear();
                varname = e->getComment();
            }
            firstTime = false;
            counter++;
            nextPos = firstOut[counter+1];
        }
        vec.push_back(e);
    }
    addToForest(vec, varname, c++);
    adapter->saveBDDArray(base, suffix);
    std::set<std::pair<int, std::string>> ts;
    for(auto& head : adapter->getStringHeads())
        ts.insert(std::pair<int, std::string>(adapter->nodecount(head),
                                            head));
    for(auto& p : ts) {
            std::cout   << std::setw(50) << std::left << p.second
                        << " " << std::setw(10) << p.first
                        << " nodes " << std::endl;
    }
    for(int i = 0;  i < adapter->getFunctionHeads().size(); i++)
        if (adapter->getFunctionHeads()[i] == adapter->getZero())
            std::cout << "Head " << adapter->getStringHeads()[i] << " is false" << std::endl;

}
