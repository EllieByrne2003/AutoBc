#include "population.hpp"

#include <algorithm>
#include <iostream>
#include <ostream>
#include <iomanip>
#include <string>
#include <vector>
#include <random>
#include <thread>

#include "../abc.hpp"

#define CHANGE_CHANCE (1.0 / 3.0)
#define REMOVE_CHANCE (1.0 / 3.0)
#define ADD_CHANCE    (1.0 / 3.0)

Population::Population(const std::string &finalFormat, const std::string &priority, const int size, const int length, Abc_Ntk_t *base) :
    executionTree(base), finalFormat(finalFormat), priority(priority), size(size) {
    while(indivduals.size() <= size) {
        indivduals.push_back(Individual(length));
    }
}

Population::~Population() {
    std::cout << "Destroyed population" << std::endl;
}

const Individual & Population::getRandomIndividual(const int sampleSize) {
    static std::random_device rd;
    static std::mt19937 gen(rd());
    static std::uniform_int_distribution<size_t> dist(0, sampleSize - 1);
    return indivduals[dist(gen)];
}


Stage Population::getStage() {
    const int stage = generation % 10;
    if(stage < 4) {
        return EXPANSION;
    } else if(stage < 6) {
        return COMPETITION;
    } else if(stage < 8) {
        return REFINEMENT;
    } else {
        return REDUCTION;
    }
}

void Population::createNewGeneration() {
    std::vector<Individual> newGen;

    switch(currentStage) {
        case EXPANSION:
            // High addition chance/opportunities, high crossover, low rest
            createClones(newGen, size * 0.1);
            createMutants(newGen, size * 0.6, 0.5);
            createChildren(newGen, size * 0.3, 0.5);

            break;
        case COMPETITION:
            // High crossover, high coarse mutation, low rest
            createClones(newGen, size * 0.1);
            createMutants(newGen, size * 0.45, 0.5);
            createChildren(newGen, size * 0.45, 0.5);

            break;
        case REFINEMENT:
            // High cloning, high coarse mutation, high fine mutation, low rest
            createClones(newGen, size * 0.3);
            createMutants(newGen, size * 0.5, 0.5);
            createChildren(newGen, size * 0.2, 0.5);

            break;
        case REDUCTION:
            // High cloning 2 per, high removal, low rest
            createClones(newGen, size * 0.25);
            // createClones(newGen, size * 0.2);
            createMutants(newGen, size * 0.5, 0.5);
            createChildren(newGen, size * 0.15, 0.5);

            break;
        default:
            // TODO put some error message here

            // Clone whole gen and nothing more
            createClones(newGen, size);
            break;
    }

    // Fill remaining space with clones
    createClones(newGen, size - newGen.size());

    indivduals = newGen;
}


void Population::createClones(std::vector<Individual> &newGen, const int num) {
    for(int i = 0; i < num; i++) {
        // std::cout << "Cloning: " << indivduals[i] << std::endl;
        newGen.push_back(indivduals[i]);
    }
}

void Population::createChildren(std::vector<Individual> &newGen, const int num, const float portion) {
    assert(portion >= 0.0 && portion <= 1.0);

    for(int i = 0; i < num ; i++) {
        const Individual &parent1 = getRandomIndividual(size * portion);
        const Individual &parent2 = getRandomIndividual(size * portion);

        newGen.push_back(Individual(parent1, parent2));
    }
}

void Population::createMutants(std::vector<Individual> &newGen, const int num, const float portion) {
    MutationParams params;

    switch(currentStage) {
        case EXPANSION:
            // High addtion, low rest
            params.removalAttempts = 1;
            params.removalChance = 0.1;

            params.coarseMutationAttempts = 1;
            params.coarseMutationChance = 0.1;

            params.fineMutationAttempts = 1;
            params.fineMutationChance = 0.1;

            params.additionAttempts = 4;
            params.additionChance = 0.5;

            break;
        case COMPETITION:
            // High coarse mutation, low rest
            params.removalAttempts = 1;
            params.removalChance = 0.1;

            params.coarseMutationAttempts = 4;
            params.coarseMutationChance = 0.5;

            params.fineMutationAttempts = 1;
            params.fineMutationChance = 0.1;
            
            params.additionAttempts = 1;
            params.additionChance = 0.1;
            break;
        case REFINEMENT:
            // High coarse mutation, high fine mutation, low rest
            params.removalAttempts = 1;
            params.removalChance = 0.1;

            params.coarseMutationAttempts = 4;
            params.coarseMutationChance = 0.5;

            params.fineMutationAttempts = 4;
            params.fineMutationChance = 0.5;
            
            params.additionAttempts = 1;
            params.additionChance = 0.1;
            break;
        case REDUCTION:
            // High removal, low rest
            params.removalAttempts = 4;
            params.removalChance = 0.5;

            params.coarseMutationAttempts = 1;
            params.coarseMutationChance = 0.1;

            params.fineMutationAttempts = 1;
            params.fineMutationChance = 0.1;
            
            params.additionAttempts = 1;
            params.additionChance = 0.1;
            break;
        default:
            // TODO put some error here
            break;
    }

    for(int i = 0; i < num; i++) {
        newGen.push_back(Individual(getRandomIndividual(size * portion), params));
    }
}

Stage Population::runGeneration(Abc_Frame_t **pAbc, const int nThreads) {
    // Insert each member into the tree
    executionTree.insert(indivduals, generation, "aig", finalFormat); // TODO need to check and pass input type

    // Execute all scripts and sub-scripts in the tree
    std::vector<std::thread> threads;
    for(int i = 0; i < nThreads; i++) {
        threads.emplace_back(&ExecutionTree::executeAll, &executionTree, pAbc[i], generation);
    }

    // Wait for the above to finish
    for(std::thread &thread : threads) {
        thread.join();
    }

    // Get and apply results to all individuals
    for(Individual &indivdual : indivduals) {
        const Result *result = executionTree.getResult(indivdual, pAbc[0], generation, "aig", finalFormat); // TODO need to check and pass input type
        indivdual.calculateFitness(*result);
    }

    // Prune execution tree to save memory
    executionTree.prune(generation);

    // Sort individuals by fittest
    if(priority == "levels") {
        std::sort(indivduals.begin(), indivduals.end(), Individual::prioritizeLevels);
    } else if(priority == "gates") {
        std::sort(indivduals.begin(), indivduals.end(), Individual::prioritizeGates);
    }

    // Print results of current run and best individual
    const Individual &fittest = getFittest();

    std::cout << "Generation " << std::setfill('0') << std::setw(3) << generation << " finished" << std::endl;
    std::cout << "\tFittest" << std::endl;
    std::cout << "\t\tChromosome " << std::endl;
    std::cout << "\t\t\tGenes : " << fittest.getChromosomeString() << std::endl;
    std::cout << "\t\t\tLength: " << fittest.getLength() << std::endl;
    std::cout << "\t\tScript: "   << fittest.getScript("aig", finalFormat) << std::endl;
    std::cout << "\t\tLevels: "   << fittest.getLevels() << std::endl;
    std::cout << "\t\tGates : "   << fittest.getGates() << std::endl;

    // Find new stage
    currentStage = getStage();

    // Create next generation to test
    createNewGeneration();

    generation++;
    return currentStage;
}

const Individual & Population::getFittest()
{
    return indivduals[0];
}