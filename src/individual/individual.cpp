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

Individual::Individual(const Individual &parent1, const Individual &parent2) {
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

void Individual::calculateFitness(const Result &result) {
    calculated = true;

    error = result.error;
    equivalent = result.equivalent;
    nGates = result.numGates;
    nLevels = result.numLevels;
}

std::vector<std::string> Individual::getCommands(const std::string &inputType, const std::string &outputType) const {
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

    // Prefer fewer levels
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

    // Prefer fewer levels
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

std::string Individual::getChromosomeString() const {
    std::string combined = "[";

    for(int i = 0; i < chromosone.size(); i++) {
        const Gene &gene = chromosone[i];

        combined += gene.getCommand();
        combined += gene.getArgs();
        
        if(i < chromosone.size() - 1) {
            combined += ", ";
        }
    }

    combined += "]";

    return combined;
}
    
int Individual::getLength() const {
    return chromosone.size();
}

std::string Individual::getScript(const std::string &inputType, const std::string &outputType) const {
    const std::vector<std::string> commands = getCommands(inputType, outputType);
    std::string script = "";

    for(int i = 0; i < commands.size(); i++) {
        const std::string &command = commands[i];

        script += command;
        script += ";";

        if(i < commands.size() - 1) {
            script += " ";
        }
    }

    return script;
}

int Individual::getLevels() const {
    return nLevels;
}

int Individual::getGates() const {
    return nGates;
}

json::object Individual::to_json() const {
    json::object indivdual;

    indivdual["genes"] = json::array();
    for(const Gene &gene : chromosone) {
        indivdual["genes"].as_array().push_back(gene.toJson());
    }

    return indivdual;
}