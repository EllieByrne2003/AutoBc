#include "individual.hpp"

#include <boost/json/array.hpp>
#include <chrono>
#include <iomanip>
#include <iostream>

#include "../abc.hpp"
#include "../constants.hpp"

#include "../genome/genome.hpp"
#include "../utils/random.hpp"

#define CHANGE_RATE 0.1
#define REMOVE_RATE 0.1
#define ADD_RATE 0.1

// #define REMOVAL_NUM 1
// #define ADDITION_NUM 1

Individual::Individual() {

}

Individual::Individual(const std::vector<Gene> &chromosone) : chromosone(chromosone) {

}

Individual::Individual(const int chromosoneLength) {
    for(int i = 0; i < chromosoneLength; i++) {
        chromosone.push_back(Genome::getInstance().getRandomGene());
    }
}

Individual::Individual(const Individual &individual, const MutationParams &params){
    this->chromosone = individual.chromosone;

    for(int i = 0; i < params.removalAttempts; i++) {
        if(this->chromosone.size() <= 0) {
            break;
        }

        if(params.removalChance > randomFloat(0.0f, 1.0f)) {
            const int pos = randomInt(0, this->chromosone.size() - 1);
            this->chromosone.erase(this->chromosone.begin() + pos);
        }        
    }

    // TODO make a proper note that coarse mutation changes genes and fine changes params
    for(int i = 0; i < params.coarseMutationAttempts; i++) {
        if(this->chromosone.size() <= 0) {
            break;
        }

        if(params.coarseMutationChance > randomFloat(0.0f, 1.0f)) {
            const int pos = randomInt(0, this->chromosone.size() - 1);
            this->chromosone[pos] = Genome::getInstance().getRandomGene();            
        }
    }

    for(int i = 0; i < params.fineMutationAttempts; i++) {
        if(this->chromosone.size() <= 0) {
            break;
        }

        if(params.fineMutationChance > randomFloat(0.0f, 1.0f)) {
            const int pos = randomInt(0, this->chromosone.size() - 1);
            this->chromosone[pos] = this->chromosone[pos].mutate();
            
        }
    }

    for(int i = 0; i < params.additionAttempts; i++) {
        if(params.additionChance > randomFloat(0.0f, 1.0f)) {
            const int pos = randomInt(0, this->chromosone.size());
            this->chromosone.insert(this->chromosone.begin() + pos, Genome::getInstance().getRandomGene());
        }        
    }
}

// Individual::Individual(const Individual &individual, const float mutationRate) {
//     // for(int i = 0; i < individual.chromosone.size(); i++) {
//     //     if(mutationRate < randomFloat(0.0, 1.0)) {
//     //         this->chromosone.push_back(individual.chromosone[i]);
//     //     } else {
//     //         this->chromosone.push_back(Genome::getInstance().getRandomGene());
//     //     }
//     // }

//     // Copy the chromosone
//     this->chromosone = individual.chromosone;

//     // First remove, then mutate then add
//     // TODO can have these be global and altered in between generations and set to constant at start
//     const float additionChance = 0.1f;
//     const int additionAttempts = 1;

//     const float mutationChance = 0.1f;
//     const int mutationAttempts = 1;
    
//     const float removalChance = 0.1f;
//     const int removalAttempts = 1;
    
//     for(int i = 0; i < removalAttempts; i++) {
//         if(removalChance > randomFloat(0.0f, 1.0f)) {
//             this->chromosone;
//         }        
//     }

//     for(int i = 0; i < mutationAttempts; i++) {
//         if(mutationChance > randomFloat(0.0f, 1.0f)) {
            
//         }
//     }

//     for(int i = 0; i < additionAttempts; i++) {
//         if(additionChance > randomFloat(0.0f, 1.0f)) {
            
//         }        
//     }


//     const float mutationType = randomFloat(0.0, 1.0);
//     if(mutationType < 1.0 / 3.0) {
//         // Mutate random genes
//         for(int i = 0; i < individual.chromosone.size(); i++) {
//             if(mutationRate > randomFloat(0.0, 1.0)) {
//                 this->chromosone.push_back(individual.chromosone[i]);
//             } else {
//                 this->chromosone.push_back(Genome::getInstance().getRandomGene());
//             }
//         }
//     } else if(mutationType < 2.0 / 3.0) {
//         // Add random genes

//         // Add gene before
//         if(mutationRate < randomFloat(0.0, 1.0)) {
//             chromosone.push_back(Genome::getInstance().getRandomGene());
//         }

//         for(int i = 0; i < individual.chromosone.size(); i++) {
//             this->chromosone.push_back(individual.chromosone[i]);
            
//             // Add gene after gene copy
//             if(mutationRate > randomFloat(0.0, 1.0)) {
//                 this->chromosone.push_back(Genome::getInstance().getRandomGene());
//             }
//         }
//     } else {
//         // Remove random genes
//         for(int i = 0; i < individual.chromosone.size(); i++) {
//             if(mutationRate > randomFloat(0.0, 1.0)) {
//                 this->chromosone.push_back(individual.chromosone[i]);
//             }
//         }
//     }
// }

Individual::Individual(const Individual &parent1, const Individual &parent2) {
    // // Simple random chance
    // for(int i = 0; i < parent1.chromosone.size(); i++) {
    //     if(randomBool()) {
    //         this->chromosone.push_back(parent1.chromosone[i]);
    //     } else {
    //         this->chromosone.push_back(parent2.chromosone[i]);
    //     }
    // }

    // // Single point crossover, 0 <= length <= combined length of parents
    // int cross1 = randomInt(0, parent1.chromosone.size() - 1);
    // int cross2 = randomInt(0, parent2.chromosone.size() - 1);
    // for(int i = 0; i < cross1; i++) {
    //     chromosone.push_back(parent1.chromosone[i]);
    // }

    // for(int i = cross2; i < parent2.chromosone.size(); i++) {
    //     chromosone.push_back(parent2.chromosone[i]);
    // }

    // Single point crossover, avg length of parents
    std::pair<int, int> crosses = randomIntPair({0, parent1.chromosone.size() - 1}, {0, parent2.chromosone.size() - 1});

    for(int i = 0; i < crosses.first; i++) {
        chromosone.push_back(parent1.chromosone[i]);
    }

    for(int i = crosses.second; i < parent2.chromosone.size(); i++) {
        chromosone.push_back((parent2.chromosone[i]));
    }
}
    
Individual Individual::clone(const Individual &indivdual) {
    return Individual(indivdual);
}

Individual Individual::mutate(const Individual &indivdual) {
    std::vector<Gene> mutatedChromosome = indivdual.chromosone;

    const int maxRemovals = std::min(5, int(mutatedChromosome.size() / 10));
    for(int i = 0; i < maxRemovals; i++) {
        const int pos = randomInt(0, mutatedChromosome.size() - 1);
        mutatedChromosome.erase(mutatedChromosome.begin() + pos);
    }

    const int maxAlterations = std::min(5, int(mutatedChromosome.size() / 10));
    for(int i = 0; i < maxAlterations; i++) {
        const int pos = randomInt(0, mutatedChromosome.size() - 1);

        if(randomBool()) {
            mutatedChromosome[pos] = Genome::getInstance().getRandomGene();
        } else {
            mutatedChromosome[pos] = mutatedChromosome[pos].mutate(); // TODO don't like this, just have .mutate() later
        }
    }

    const int maxAdditions = std::min(5, int(mutatedChromosome.size() / 10));
    for(int i = 0; i < maxAdditions; i++) {
        const int pos = randomInt(0, mutatedChromosome.size());
        mutatedChromosome.insert(mutatedChromosome.begin() + pos, Genome::getInstance().getRandomGene());
    }

    return Individual(mutatedChromosome);
}

Individual Individual::singlePointCross(const Individual &p1, const Individual &p2) {
    std::vector<Gene> childChromosome;
    
    std::pair<int, int> crosses = randomIntPair({ 0, p1.chromosone.size() - 1 }, { 0, p2.chromosone.size() - 1 });

    for(int i = 0; i < crosses.first; i++) {
        childChromosome.push_back(p1.chromosone[i]);
    }

    for(int i = crosses.second; i < p2.chromosone.size(); i++) {
        childChromosome.push_back(p2.chromosone[i]);
    }

    return Individual(childChromosome);
}

Individual::~Individual() {

}

// void Individual::calculateFitness(Abc_Frame_t *pAbc) {
//     // Is a clone, fitness known already
//     if(calculated) {
//         return;
//     }

//     std::string ntkType = "aig"; // TODO fix, the netwokr might not be aig after loading

//     // Step 1: Run through all commands in chromosone
//     for(const Gene &gene : chromosone) {
//         // std::cout << gene.getCommand() << std::endl;
//         std::cout << "Running: " << gene.getCommand(ntkType) << std::endl;
//         ntkType = gene.execute(pAbc, ntkType);

//         if(ntkType == "error") {
//             error = true;
//             return;
//         }
//     }

//     // Turn back into AIG for analysis
//     if(ntkType == "logic" || ntkType == "logic-sop") {
//         Cmd_CommandExecute(pAbc, "strash");
//     }

//     // TODO segfault causes by this command
//     // Step 2: Run appropiate commands to get fitness values
//     if(Abc_ApiCec(pAbc, 1, (char **) &"cec")) { // TODO possibility of ambiguity
//         equivalent = false;
//     } else {
//         equivalent = true;
//     }
//     // equivalent = true;
    
//     nGates = Abc_NtkNodeNum(Abc_FrameReadNtk(pAbc));
//     nLevels = Abc_NtkLevel(Abc_FrameReadNtk(pAbc));

//     calculated = true;
// }

void Individual::calculateFitness(const Result &result) {
    calculated = true;

    error = result.error;
    equivalent = result.equivalent;
    nGates = result.numGates;
    nLevels = result.numLevels;
}

std::vector<std::string> Individual::getScript(const std::string &inputType, const std::string &outputType) const {
    std::vector<std::string> script;

    std::string currentType = inputType;
    for(const Gene &gene : chromosone) {
        const std::string geneInputType  = gene.getInput();
        const std::string geneOutputType = gene.getOutput();

        if(currentType == "aig") {
            if(geneInputType == "aig") {
                // Do nothing
            } else if(geneInputType == "logic") {
                script.push_back("logic");
            } else if(geneInputType == "logic-sop") {
                script.push_back("logic");
                script.push_back("sop");
            } else if(geneInputType == "logic-bdd") {
                script.push_back("logic");
                script.push_back("bdd");                
            }
        } else if(currentType == "logic") {
            if(geneInputType == "aig") {
                script.push_back("strash");
            } else if(geneInputType == "logic") {
                // Do nothing       
            } else if(geneInputType == "logic-sop") {
                script.push_back("sop");
            } else if(geneInputType == "logic-bdd") {
                script.push_back("bdd");
            }
        } else if(currentType == "logic-sop") {
            if(geneInputType == "aig") {
                script.push_back("strash");
            } else if(geneInputType == "logic") {
                // Do nothing                
            } else if(geneInputType == "logic-sop") {
                // Do nothing                
            } else if(geneInputType == "logic-bdd") {
                script.push_back("bdd");
            }
        } else if(currentType == "logic-bdd") {
            if(geneInputType == "aig") {
                script.push_back("strash");
            } else if(geneInputType == "logic") {
                // Do nothing                
            } else if(geneInputType == "logic-sop") {
                script.push_back("sop");
            } else if(geneInputType == "logic-bdd") {
                // Do nothing                
            }
        }

        script.push_back(gene.getCommand() + gene.getArgs());
        currentType = geneOutputType;
    }

    if(currentType == "aig") {
        if(outputType == "aig") {
            // Do nothing
        } else if(outputType == "logic-sop") {
            script.push_back("logic");
            script.push_back("sop");
        } else if(outputType == "logic-bdd") {
            script.push_back("logic");
            script.push_back("bdd");                
        } else if(outputType.starts_with("logic")) {
            std::string faninNum = outputType.substr(outputType.find('-') + 1);

            script.push_back("if -K " + faninNum);
        }
    } else if(currentType == "logic") {
        if(outputType == "aig") {
            script.push_back("strash");
        } else if(outputType == "logic") {
            // Do nothing       
        } else if(outputType == "logic-sop") {
            script.push_back("sop");
        } else if(outputType == "logic-bdd") {
            script.push_back("bdd");
        } else if(outputType.starts_with("logic")) {
            std::string faninNum = outputType.substr(outputType.find('-') + 1);

            script.push_back("strash");
            script.push_back("if -K " + faninNum);
        }
    } else if(currentType == "logic-sop") {
        if(outputType == "aig") {
            script.push_back("strash");
        } else if(outputType == "logic-sop") {
            // Do nothing                
        } else if(outputType == "logic-bdd") {
            script.push_back("bdd");
        } else if(outputType.starts_with("logic")) {
            std::string faninNum = outputType.substr(outputType.find('-') - 1);

            script.push_back("strash");
            script.push_back("renode -K " + faninNum);
        }
    } else if(currentType == "logic-bdd") {
        if(outputType == "aig") {
            script.push_back("strash");        
        } else if(outputType == "logic-sop") {
            script.push_back("sop");
        } else if(outputType == "logic-bdd") {
            // Do nothing                
        } else if(outputType.starts_with("logic")) {
            std::string faninNum = outputType.substr(outputType.find('-') - 1);

            script.push_back("strash");
            script.push_back("renode -K " + faninNum);
        }
    }

    return script;
}

// Individual Individual::mutateGenes() {
//     Individual child;

//     for(int i = 0; i < this->chromosone.size(); i++) {
//         if(CHANGE_RATE > randomFloat(0.0, 1.0)) {
//             child.chromosone.push_back(this->chromosone[i]);
//         } else {
//             child.chromosone.push_back(Genome::getInstance().getRandomGene());
//         }
//     }

//     return child;
// }

// Individual Individual::removeGenes() {
//     // Creates a child and removes x genes randomly
//     Individual child(this->chromosone);
//     if(child.chromosone.size() <= 0) {
//         return child;
//     }

//     for(int i = 0; i < MIN_REMOVAL_NUM; i++) {
//         const int index = randomInt(0, child.chromosone.size() - 1);
//         child.chromosone.erase(child.chromosone.begin() + index);
//     }

//     return child;
// }

// Individual Individual::addGenes() {
//     // Creates child and adds x genes randomly
//     Individual child(this->chromosone);
//     for(int i = 0; i < MIN_ADDITION_NUM; i++) {
//         const int index = randomInt(0, child.chromosone.size());
//         child.chromosone.insert(child.chromosone.begin() + index, Genome::getInstance().getRandomGene());
//     }

//     return child;
// }

bool operator<(const Individual &left, const Individual &right) {
    if(right.error && !left.error) {
        return false;
    } else if(!right.error && left.error) {
        return true;
    }

    if(!right.equivalent && left.equivalent) {
        return false;
    } else if(!left.equivalent && right.equivalent) {
        return true;
    }

    // Option 1: prefer fewer levels
    if(left.nLevels > right.nLevels) {
        return true;
    } else if (left.nLevels < right.nLevels) {
        return false;
    }

    if(left.nGates > right.nGates) {
        return true;
    } else if(left.nGates < right.nGates) {
        return false;
    }

    // // Option 2: Prefer fewer gates
    // if(left.nGates > right.nGates) {
    //     return true;
    // } else if(left.nGates < right.nGates) {
    //     return false;
    // }
    
    // if(left.nLevels > right.nLevels) {
    //     return true;
    // } else if (left.nLevels < right.nLevels) {
    //     return false;
    // }

    // // Prefer shorter execution times
    // if(left.timeElapsed > right.timeElapsed) {
    //     return true;
    // }

    // Prefer smaller chromosones
    if(left.chromosone.size() > right.chromosone.size()) {
        return true;
    }

    return false;
}

bool operator>(const Individual &left, const Individual &right) {
    if(left.error && !right.error) {
        return false;
    } else if(!left.error && right.error) {
        return true;
    }

    if(!left.equivalent && right.equivalent) {
        return false;
    } else if(!right.equivalent && left.equivalent) {
        return true;
    }

    // Option 1: Prefer fewer levels
    if(left.nLevels < right.nLevels) {
        return true;
    } else if (left.nLevels > right.nLevels) {
        return false;
    }

    if(left.nGates < right.nGates) {
        return true;
    } else if(left.nGates > right.nGates) {
        return false;
    }

    // // Option 2: Prefer fewer gates
    // if(left.nGates < right.nGates) {
    //     return true;
    // } else if(left.nGates > right.nGates) {
    //     return false;
    // }

    // if(left.nLevels < right.nLevels) {
    //     return true;
    // } else if (left.nLevels > right.nLevels) {
    //     return false;
    // }

    // // Prefer shorter execution times
    // if(left.timeElapsed < right.timeElapsed) {
    //     return true;
    // }

    // Prefer smaller chromosones
    if(left.chromosone.size() < right.chromosone.size()) {
        return true;
    }

    return false;        
}

bool Individual::prioritizeGates(const Individual &a, const Individual &b) {
    if(a.error != b.error) {
        return a.error < b.error;
    }

    if(a.equivalent != b.equivalent) {
        return a.equivalent > b.equivalent;
    }

    if(a.nGates != b.nGates) {
        return a.nGates < b.nGates;
    }

    if(a.nLevels != b.nLevels) {
        return a.nLevels < b.nLevels;
    }

    return a.chromosone.size() < b.chromosone.size();
}

bool Individual::prioritizeLevels(const Individual &a, const Individual &b) {
    if(a.error != b.error) {
        return a.error < b.error;
    }

    if(a.equivalent != b.equivalent) {
        return a.equivalent > b.equivalent;
    }

    if(a.nLevels != b.nLevels) {
        return a.nLevels < b.nLevels;
    }

    if(a.nGates != b.nGates) {
        return a.nGates < b.nGates;
    }

    return a.chromosone.size() < b.chromosone.size();
}

std::string Individual::getCommand() const {
    std::string ret;

    std::string ntkType = "aig"; // TODO may not be true
    for(const Gene &gene : chromosone) {
        // Add conversion if needed

        ret += gene.getCommand(ntkType) + "; "; // TODO remove this
        ntkType = gene.getOutput();
    }

    return ret.substr(0, ret.find_last_of(";")); // Remove last ';'
}

int Individual::getLevels() const {
    return nLevels;
}

int Individual::getGates() const {
    return nGates;
}

std::ostream& operator<<(std::ostream& out, const Individual& indivdual) {
    out << "Individual: " << std::endl; // TODO have some id number
    out << "\tLength: " << indivdual.chromosone.size() << std::endl;

    out << "\tChromosone: ";
    std::string ntkType = "aig"; // TODO may not be true
    // for(const Gene &gene : indivdual.chromosone) {
    //     out << gene.getCommand(ntkType) << "; "; // TODO remove this
    // }
    // out << std::endl;
    
    out << indivdual.getCommand() << std::endl;

    // TODO remove this
    out << "\tCommand: ";
    for(const std::string &command : indivdual.getScript("aig", "logic-6")) {
        out << command << "; ";
    }

    out << std::endl;

    if(indivdual.error) {
        out << "\tError: This script produces errors when run." << std::endl;
    }

    if(!indivdual.equivalent) {
        out << "\tError: This script produces a non-equivalent circuit" << std::endl;
    }

    out << "\tLevels: " << std::setfill('0') << std::setw(3) << indivdual.nLevels;
    out << "\tGates: " << std::setfill('0') << std::setw(6) << indivdual.nGates;

    return out;
}


json::object Individual::to_json() const {
    json::object indivdual;

    indivdual["genes"] = json::array();
    for(const Gene &gene : chromosone) {
        indivdual["genes"].as_array().push_back(gene.toJson());
    }

    return indivdual;
}