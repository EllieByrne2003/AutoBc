#pragma once

// Includes from standard
#include <iostream>
#include <mutex>
#include <span>
#include <set>

// Includes from third party libraries


// Includes from personal libraries


// Includes from project
#include "../individual/individual.hpp"
#include "../gene/gene.hpp"

// Forward declarations
class Chromosome;
class Result;

// Type aliases
typedef struct Abc_Frame_t_ Abc_Frame_t;
typedef struct Abc_Ntk_t_   Abc_Ntk_t;

class ExecutionTree {
private:
    class Node {
    private:
        std::set<Node, std::less<>> children;
        const std::string command;

        Node *const parent;

        Result    *result = nullptr;
        Abc_Ntk_t *ntk    = nullptr;

        std::chrono::duration<double> time;
        const int created;
        int lastUsed;

        std::mutex m;
        std::mutex resMutex;

    protected:

    public:
        Node(Abc_Ntk_t *const ntk);
        Node(const std::string &command, const int created, Node *const parent);
        ~Node();

        void insert(const std::span<const std::string> &script, const int gen);
        const Node & get(const std::span<const std::string> &script) const;
        Node & get(const std::span<const std::string> &script);

        // void executeGene(Abc_Frame_t *frame, const Gene &gene);

        void prune(const int gen); // Remove ntks this and descendants from those that aren't root, budding or growing
        void kill();  // Remove network from this Node

        bool root() const;                 // Has no parent
        bool basic() const;                // Saves barely any time
        bool simple() const;               // Saves little time
        bool complex() const;              // Saves a lot of time
        bool budding(const int gen) const; // Recently used
        bool growing(const int gen) const; // New
        
        void grow(Abc_Frame_t *frame, const int gen); // Run children commands (get their results)
        bool growable() const;                        // Has children with nullptr results

        void invalidate(); // Sets all children to error results

        const Abc_Ntk_t * getNtk(Abc_Frame_t *frame, const int gen); // Return or compute network at this stage
        Abc_Ntk_t * getNtkClone(Abc_Frame_t *frame, const int gen);  // Return or compute clone of network at this stage

        void makeResult(Abc_Frame_t *frame, const int gen);          // Compute result
        const Result * getResult(Abc_Frame_t *frame, const int gen); // Return result

        const std::string & getCommand() const;

        void print(const std::string &prefix, std::ostream &out = std::cout) const;
    };

    Node root;

protected:

public:
    ExecutionTree(Abc_Ntk_t *ntk);
    ~ExecutionTree();

    void insert(const std::span<Individual> &indivduals, const int gen, const std::string &inputType, const std::string &outputType);
    void insert(const Individual &indivdual, const int gen, const std::string &inputType, const std::string &outputType);

    const Result * getResult(const Individual &indivdual, Abc_Frame_t *frame, const int gen, const std::string &inputType, const std::string &outputType);

    void executeAll(Abc_Frame_t *frame, const int gen);
    bool executable() const;

    void prune(const int gen);

    friend bool operator<(const Node        &lhs, const Node        &rhs);
    friend bool operator<(const Node        &lhs, const std::string &rhs);
    friend bool operator<(const std::string &lhs, const Node        &rhs);

    friend std::ostream & operator<<(std::ostream &out, const ExecutionTree &executionTree);
};