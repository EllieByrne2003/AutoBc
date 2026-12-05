#pragma once

#include <limits>
#include <string>
#include <vector>
#include <chrono>

#include <boost/json/object.hpp>
namespace json = boost::json;

// #include "../chromosone/chromosone.hpp"
#include "../gene/gene.hpp"
#include "../executionTree/result.hpp"

typedef struct Abc_Frame_t_ Abc_Frame_t;

struct MutationParams {
    int additionAttempts;
    float additionChance;

    int removalAttempts;
    float removalChance;

    int coarseMutationAttempts;
    float coarseMutationChance;

    int fineMutationAttempts;
    float fineMutationChance;
};

class Individual
{
private:
    std::vector<Gene> chromosone; // TODO fix typo

    // Fitness information
    bool calculated = false;
    bool error = false;
    bool equivalent; // Whether the output circuit is equivalent
    int nGates;
    int nLevels;

public:
    // Initiaisation, create random chromosone of this length
    Individual();
    Individual(const std::vector<Gene> &chromosone);
    Individual(const int chromosoneLength);

    // Cloning, mutating and mating for working with individuals
    Individual(const Individual &individual, const MutationParams &params);
    // Individual(const Individual &individual, const float mutationRate);
    Individual(const Individual &parent1, const Individual &parent2);


    Individual(const Individual& other) = default;
    Individual& operator=(const Individual& other) = default;

    Individual(Individual&& other) noexcept = default;
    Individual& operator=(Individual&& other) noexcept = default;

    // Individual mutateGenes();
    // Individual removeGenes();
    // Individual addGenes();

    // Clone and mutation operators
    static Individual clone(const Individual &indivdual);
    static Individual mutate(const Individual &indivdual);
    
    // Crossover operators
    static Individual singlePointCross(const Individual &p1, const Individual &p2);
    // static Individual doublePointCross(const Individual &p1, const Individual &p2); // TODO implement
    // static Individual largestSameCross(const Individual &p1, const Individual &p2); // TODO implement
    
    ~Individual();

    // void calculateFitness(Abc_Frame_t *pAbc);
    std::vector<std::string> getScript(const std::string &inputType, const std::string &outputType) const;
    void calculateFitness(const Result &result);

    // Comparison operators for sorting by fitness
    friend bool operator<(const Individual &left, const Individual &right);
    friend bool operator>(const Individual &left, const Individual &right);

    static bool prioritizeGates(const Individual &a, const Individual &b);
    static bool prioritizeLevels(const Individual &a, const Individual &b);

    std::string getCommand() const;
    int getLevels() const;
    int getGates() const;

    // 
    friend std::ostream& operator<<(std::ostream& out, const Individual& indivdual);

    json::object to_json() const;
};