#include "executionTree.hpp"

// Includes from standard
#include <iostream> // TODO remove later
#include <mutex>
#include <ostream>

// Includes from third party libraries


// Includes from personal libraries


// Includes from project
#include "result.hpp"

#include "../abc.hpp"
#include "../gene/gene.hpp"

// Forward declarations


// Type aliases

ExecutionTree::Node::Node(Abc_Ntk_t *const ntk) : ntk(ntk), created(0), lastUsed(0), parent(nullptr) {

}

ExecutionTree::Node::Node(const std::string &command, const int created, Node *const parent) : command(command), created(created), lastUsed(created), parent(parent) {

}

ExecutionTree::Node::~Node() {
    Abc_NtkDelete(ntk);
    delete result;
}

void ExecutionTree::Node::insert(const std::span<const std::string> &script, const int gen) {
    if(script.empty()) {
        return;
    }

    const std::string                  &current = script.front();
    const std::span<const std::string>  next    = script.subspan(1);

    if(children.contains(current)) {
        // If child exists, call insert on it
        std::set<Node>::iterator it = children.find(current);
        const_cast<Node &>(*it).insert(next, gen);
    } else {
        // Else insert it and call insert on it
        std::set<Node>::iterator it = children.emplace(current, gen, this).first;
        const_cast<Node &>(*it).insert(next, gen);
    }
}

ExecutionTree::Node & ExecutionTree::Node::get(const std::span<const std::string> &script) {
    if(script.empty()) {
        return *this;
    }

    const std::string                  &current = script.front();
    const std::span<const std::string>  next    = script.subspan(1);

    std::set<Node>::iterator it = children.find(current);
    return const_cast<Node &>(*it).get(next);
}

void ExecutionTree::Node::prune(const int gen) {
    for(const Node &child : children) {
        const_cast<Node &>(child).prune(gen);
    }

    if(!(root() || budding(gen) || growing(gen))) {
        Abc_NtkDelete(ntk);
        ntk = nullptr;
    }
}

// #include <iostream>
// void ExecutionTree::Node::kill() {
//     std::cout << "Killing node: " << this << std::endl;

//     Abc_NtkDelete(ntk);
//     ntk = nullptr;
// }

bool ExecutionTree::Node::root() const {
    return parent == nullptr;
}

bool ExecutionTree::Node::budding(const int gen) const {
    return (gen - lastUsed) < 3;
}

bool ExecutionTree::Node::growing(const int gen) const {
    return (gen - created) < 5;
}

void ExecutionTree::Node::grow(Abc_Frame_t *frame, const int gen) {
    // std::cout << "Growing: " << command << std::endl;
    for(const Node &child : children) {
        if(child.growable())
            const_cast<Node &>(child).grow(frame, gen);
    }

   makeResult(frame, gen);
}

bool ExecutionTree::Node::growable() const {
    // There must be at least one descendant with nullptr results
    if(result == nullptr) {
        return true;
    }

    for(const Node &child : children) {
        if(child.growable()) {
            return true;
        }
    }

    return false;
}

void ExecutionTree::Node::invalidate() {
    this->result = new Result(); // TODO have function special for error

    for(const Node &child : children) {
        const_cast<Node &>(child).invalidate();
    }
}

const Abc_Ntk_t * ExecutionTree::Node::getNtk(Abc_Frame_t *frame, const int gen) {
    lastUsed = gen;
    
    if(ntk != nullptr) {
        return ntk;
    }

    // Lock parent and get network
    Abc_Ntk_t *const parentClone = parent->getNtkClone(frame, gen);
    if(parentClone == nullptr) {
        return nullptr;
    }

    // Run gene in frame
    Abc_FrameSetCurrentNetwork(frame, parentClone);
    if(Cmd_CommandExecute(frame, command.c_str())) {
        Abc_FrameDeleteAllNetworks(frame);
        return nullptr;
    }

    // Retrieve new network, copy it and return it
    ntk = Abc_NtkDup(Abc_FrameReadNtk(frame));
    Abc_FrameDeleteAllNetworks(frame);
    return Abc_NtkDup(ntk);
}

Abc_Ntk_t * ExecutionTree::Node::getNtkClone(Abc_Frame_t *frame, const int gen) {
    std::unique_lock lock(m);
    return Abc_NtkDup(getNtk(frame, gen));
}

void ExecutionTree::Node::makeResult(Abc_Frame_t *frame, const int gen) {
    // Check that no one else has the lock
    if(!resMutex.try_lock()) {
        return;
    }

    // Check that the work hasn't been done
    if(result != nullptr) {
        resMutex.unlock();
        return;
    }

    // Get the network
    // Abc_Ntk_t *const ntk = const_cast<Abc_Ntk_t *>(getNtk(frame, gen));
    Abc_Ntk_t *const clone = getNtkClone(frame, gen);

    // If nullptror non-equivalent, set error
    if(clone == nullptr) {
        result = new Result(); // TODO have function for pointer to single error result
        return;
    }

    // Check levels
    int levels;
    if(Abc_NtkIsStrash(clone)) {
        levels = Abc_AigLevel(clone);
    } else {
        levels = Abc_NtkLevel(clone);
    }

    // Check gates
    const int gates = Abc_NtkNodeNum(clone);

    // Check equivalence
    Abc_FrameSetCurrentNetwork(frame, clone);
    const bool equivalent = !Abc_ApiCec(frame, 1, (char **) &"cec");
    Abc_FrameDeleteAllNetworks(frame);

    result = new Result(false, equivalent, levels, gates);
    resMutex.unlock();
}

const Result * ExecutionTree::Node::getResult() const {
    return result;
}

const std::string & ExecutionTree::Node::getCommand() const {
    return command;
}

void ExecutionTree::Node::print(const std::string &prefix, std::ostream &out) const {
    out << command << std::endl;

    if(children.size() > 0) {
        out << prefix << "|ntk:    " << ntk << std::endl;
        
        if(ntk != nullptr) {
            out << prefix << "|├levels: " << (Abc_NtkIsStrash(ntk) ? Abc_AigLevel(ntk) : Abc_NtkLevel(ntk)) << std::endl;
            out << prefix << "|└gates:  " << Abc_NtkNodeNum(ntk) << std::endl;
        }

        out << prefix << "|result: " << result << std::endl;
        if(result != nullptr) {
            out << prefix << "|├levels: " << result->numLevels << std::endl;
            out << prefix << "|└gates:  " << result->numGates << std::endl;
        }
    } else {
        out << prefix << " ntk:    " << ntk << std::endl;
        if(ntk != nullptr) {
            out << prefix << " ├levels: " << (Abc_NtkIsStrash(ntk) ? Abc_AigLevel(ntk) : Abc_NtkLevel(ntk)) << std::endl;
            out << prefix << " └gates:  " << Abc_NtkNodeNum(ntk) << std::endl;
        }

        out << prefix << " result: " << result << std::endl;
        if(result != nullptr) {
            out << prefix << " ├levels: " << result->numLevels << std::endl;
            out << prefix << " └gates:  " << result->numGates << std::endl;
        }
    }

    // ├└│
    // const std::string childPrefix =  
    for(int i = 0; i < children.size(); i++) {
        std::set<Node>::const_iterator it = children.begin();
        std::advance(it, i);

        const Node &child = *it;

        if(i < children.size() - 1) {
            // Not at last yet
            std::cout << prefix << "├";
            child.print(prefix + "|", out);
        } else {
            // At last
            std::cout << prefix << "└";
            child.print(prefix + " ", out);
        }
    }
}

/**
    Actual tree stuff
*/

ExecutionTree::ExecutionTree(Abc_Ntk_t *ntk) : root(ntk) {

}

ExecutionTree::~ExecutionTree() {

}

void ExecutionTree::insert(const std::span<Individual> &indivduals, const int gen, const std::string &inputType, const std::string &outputType) {
    for(const Individual &indivdual : indivduals) {
        insert(indivdual, gen, inputType, outputType);
    }
}

void ExecutionTree::insert(const Individual &indivdual, const int gen, const std::string &inputType, const std::string &outputType) {
    const std::vector<std::string> script = indivdual.getScript(inputType, outputType);

    root.insert(script, gen);
}

const Result * ExecutionTree::getResult(const Individual &indivdual, const std::string &inputType, const std::string &outputType) {
    const std::vector<std::string> script = indivdual.getScript(inputType, outputType);

    return root.get(script).getResult();
}

void ExecutionTree::executeAll(Abc_Frame_t *frame, const int gen) {
    root.grow(frame, gen);
}

bool ExecutionTree::executable() const {
    return root.growable();
}

void ExecutionTree::prune(const int gen) {
    root.prune(gen);
}

bool operator<(const ExecutionTree::Node &lhs, const ExecutionTree::Node &rhs) {
    return lhs.getCommand() < rhs.getCommand();
}

bool operator<(const ExecutionTree::Node &lhs, const std::string &rhs) {
    return lhs.getCommand() < rhs;
}

bool operator<(const std::string &lhs, const ExecutionTree::Node &rhs) {
    return lhs < rhs.getCommand();
}

std::ostream & operator<<(std::ostream &out, const ExecutionTree &executionTree) {
    executionTree.root.print("", out);

    return out;
}