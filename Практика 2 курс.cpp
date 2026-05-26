#include <vector>
#include <iostream>
#include <cmath>
#include <random>
#include <utility>
#include <algorithm>
#include <iomanip>
#include <fstream>
#include <locale>

using namespace std;

const int INTERVAL_A = 1;
const int INTERVAL_B = 5;
const int CHROMOSOME_LENGTH = 3;

//Генератор случайных чисел
random_device rd;
mt19937 gen(rd());

struct Individual {
    vector<bool> chromosome;
    int x;
    double targetFunction;

    Individual() {
        chromosome.resize(CHROMOSOME_LENGTH);
        x = 0.0;
        targetFunction = 0.0;
    }
};

vector<bool> intToChromosome(int decimalValue, int length) {
    vector<bool> chrom(length);
    for (int i = length - 1; i >= 0; --i) {
        chrom[i] = decimalValue % 2;
        decimalValue /= 2;
    }
    return chrom;
}

//Перевод из массива нулей и единиц в десятичное число
int decode(const vector<bool>& chromosome) {
    int decimalValue = 0;

    for (int i = 0; i < chromosome.size(); i++) {
        decimalValue += chromosome[i] * (1 << (chromosome.size() - 1 - i));
    }

    int intervalSize = INTERVAL_B - INTERVAL_A + 1;

    return INTERVAL_A + (decimalValue % intervalSize);
}

//Расчет целевой функции и x
void evaluate(Individual& ind) {
    ind.x = decode(ind.chromosome);
    ind.targetFunction = 5 * pow(ind.x, 3) - 4;
}

//Стратегия одеяла II(A)
void genBlanket(vector<Individual>& population) {
    
    for (int i = 0; i < population.size(); i++) {
        int value = INTERVAL_A + (i % (INTERVAL_B - INTERVAL_A + 1));
        int encoded = value - INTERVAL_A;

        population[i].chromosome = intToChromosome(encoded, CHROMOSOME_LENGTH);
    }
}

//Стратегия дробовика II(B)
void genShotgun(vector<Individual>& population) {
    uniform_int_distribution<> dis(0, 1);
    for (int i = 0; i < population.size(); i++) {
        for (int j = 0; j < CHROMOSOME_LENGTH; j++) {
            population[i].chromosome[j] = dis(gen);
        }
    }
}

//Создание популяции I(A) + II(A,B)
vector<Individual> createPopulation(int size, char initStrategy) {
    vector<Individual> population(size);
    if (initStrategy == 'A') {
        genBlanket(population);
    }
    else if (initStrategy == 'B') {
        genShotgun(population);
    }

    for (int i = 0; i < size; i++) {
        evaluate(population[i]);
    }
    return population;
}


int getHammingDistance(const vector<bool>& chrom1, const vector<bool>& chrom2) {
    int distance = 0;
    for (int i = 0; i < chrom1.size(); i++) {
        if (chrom1[i] != chrom2[i]) distance++;
    }
    return distance;
}

//Элитный отбор III(C)
pair<int, int> selectElite(const vector<Individual>& population) {
    int bestIdx = 0;
    int secondBestIdx = 1;

    if (population[secondBestIdx].targetFunction < population[bestIdx].targetFunction) {
        swap(bestIdx, secondBestIdx);
    }

    for (int i = 2; i < population.size(); i++) {
        if (population[i].targetFunction < population[bestIdx].targetFunction) {
            secondBestIdx = bestIdx;
            bestIdx = i;
        }
        else if (population[i].targetFunction < population[secondBestIdx].targetFunction) {
            secondBestIdx = i;
        }
    }
    return { bestIdx, secondBestIdx }; 
}

//Инбридинг III(E)
pair<int, int> selectInbreeding(const vector<Individual>& population) {
    uniform_int_distribution<> dis(0, population.size() - 1);
    int idx1 = dis(gen);
    int idx2 = -1;
    int minDistance = CHROMOSOME_LENGTH + 1;

    for (int i = 0; i < population.size(); i++) {
        if (i == idx1) continue;

        int dist = getHammingDistance(population[idx1].chromosome, population[i].chromosome);
        if (dist < minDistance) {
            minDistance = dist;
            idx2 = i;
        }
    }
    return { idx1, idx2 };
}

pair<int, int> selectParents(const vector<Individual>& population, char selectionStrategy) {
    if (selectionStrategy == 'C') {
        return selectElite(population);
    }
    else {
        return selectInbreeding(population);
    }
}

//Стандартный двухточечный кроссинговер IV(B)
pair<vector<bool>, vector<bool>> crossoverTwoPoint(
    const vector<bool>& p1,
    const vector<bool>& p2)
{
    int point1 = 1;
    int point2 = 2;

    vector<bool> child1(CHROMOSOME_LENGTH);
    vector<bool> child2(CHROMOSOME_LENGTH);

    for (int i = 0; i < CHROMOSOME_LENGTH; i++) {
        if (i < point1 || i >= point2) {
            child1[i] = p1[i];
            child2[i] = p2[i];
        }
        else {
            child1[i] = p2[i];
            child2[i] = p1[i];
        }
    }

    return { child1, child2 };
}

//Упорядочивающий одноточечный IV(E)
pair<vector<bool>, vector<bool>> crossoverSinglePoint(const vector<bool>& p1, const vector<bool>& p2) {
    int point = 2; // Точка разреза (индекс 2) строго по тексту отчета
    vector<bool> child1(CHROMOSOME_LENGTH);
    vector<bool> child2(CHROMOSOME_LENGTH);

    for (int i = 0; i < CHROMOSOME_LENGTH; i++) {
        if (i < point) {
            child1[i] = p1[i];
            child2[i] = p2[i];
        }
        else {
            child1[i] = p2[i];
            child2[i] = p1[i];
        }
    }
    return { child1, child2 };
}

//Оператор кроссинговера на основе «Золотого сечения» IV(L)
pair<vector<bool>, vector<bool>> crossoverGoldenRatio(const vector<bool>& p1, const vector<bool>& p2) {
    int goldenPoint = round(CHROMOSOME_LENGTH * 0.618);
    vector<bool> child1(CHROMOSOME_LENGTH);
    vector<bool> child2(CHROMOSOME_LENGTH);

    for (int i = 0; i < CHROMOSOME_LENGTH; i++) {
        if (i < goldenPoint) {
            child1[i] = p1[i];
            child2[i] = p2[i];
        }
        else {
            child1[i] = p2[i];
            child2[i] = p1[i];
        }
    }
    return { child1, child2 };
}

pair<vector<bool>, vector<bool>> applyCrossover(const vector<bool>& p1, const vector<bool>& p2, char crossoverStrategy) {
    if (crossoverStrategy == 'B') return crossoverTwoPoint(p1, p2);
    if (crossoverStrategy == 'E') return crossoverSinglePoint(p1, p2);
    return crossoverGoldenRatio(p1, p2);
}

//Простая мутация V(A)
void mutateSimple(vector<bool>& chromosome) {
    uniform_int_distribution<> dis(0, CHROMOSOME_LENGTH - 1);
    int targetBit = dis(gen);
    chromosome[targetBit] = !chromosome[targetBit];
}

//Инверсия V(F)
void mutateInversion(vector<bool>& chromosome) {
    uniform_int_distribution<> dis(0, CHROMOSOME_LENGTH - 1);
    int point1 = dis(gen);
    int point2 = dis(gen);

    if (point1 > point2) swap(point1, point2);
    if (point1 == point2) return;

    int left = point1;
    int right = point2;
    while (left < right) {
        bool temp = chromosome[left];
        chromosome[left] = chromosome[right];
        chromosome[right] = temp;
        left++;
        right--;
    }
}

void applyMutation(vector<bool>& chromosome, char mutationStrategy) {
    if (mutationStrategy == 'A')
        mutateSimple(chromosome);
    else if (mutationStrategy == 'F') 
        mutateInversion(chromosome);
}

bool compareIndividuals(const Individual& a, const Individual& b) {
    return a.targetFunction < b.targetFunction;
}

//Элитный отбор выживших VI(B)
void selectSurvivalElite(vector<Individual>& population, const vector<Individual>& children) {
    vector<Individual> combinedPool = population;
    for (const auto& child : children) {
        combinedPool.push_back(child);
    }
    sort(combinedPool.begin(), combinedPool.end(), compareIndividuals);
    for (int i = 0; i < population.size(); i++) {
        population[i] = combinedPool[i];
    }
}

int main()
{
    setlocale(LC_ALL, "RU");

    

    int populationSize = 10;
    int generations = 50;
    double crossoverProbability = 0.7;
    double mutationProbability = 0.2;

    char initStrat, selectStrat, crossStrat, mutatStrat;

    cout << "--------------------------------------------------" << endl;
    cout << "   НАСТРОЙКА ПАРАМЕТРОВ ГЕНЕТИЧЕСКОГО АЛГОРИТМА   " << endl;
    cout << "--------------------------------------------------" << endl;
    cout << "Текущие числовые параметры по умолчанию:" << endl;
    cout << "1.Размер популяции: " << populationSize << endl;
    cout << "2.Количество поколений: " << generations << endl;
    cout << "3.Вероятность кроссинговера: " << crossoverProbability << endl;
    cout << "4.Вероятность мутации: " << mutationProbability << endl;
    cout << "--------------------------------------------------" << endl;

    int modeChoice = 1;

    cout << "Выберите режим (1 - Использовать параметры по умолчанию, 2 - Ввести вручную): ";
    cin >> modeChoice;
    cout << "--------------------------------------------------" << endl;

    if (modeChoice == 2) {
        cout << "Введите размер популяции: ";
        cin >> populationSize;
        if (populationSize < 2) populationSize = 2;

        cout << "Введите количество поколений: ";
        cin >> generations;

        cout << "Введите вероятность кроссинговера: ";
        cin >> crossoverProbability;

        cout << "Введите вероятность мутации: ";
        cin >> mutationProbability;
    }

    cout << "--------------------------------------------------" << endl;
    do {
        cout << "II. Нач. популяция (A - Одеяло, B - Дробовик): ";
        cin >> initStrat;
        initStrat = toupper(initStrat);
    } while (initStrat != 'A' && initStrat != 'B');

    do {
        cout << "III. Селекция пар (C - Элитная, E - Инбридинг): ";
        cin >> selectStrat;
        selectStrat = toupper(selectStrat);
    } while (selectStrat != 'C' && selectStrat != 'E');

    do {
        cout << "IV. Кроссинговер (B - 2-точечный, E - Одноточечный, L - Золотое сечение): ";
        cin >> crossStrat;
        crossStrat = toupper(crossStrat);
    } while (crossStrat != 'B' && crossStrat != 'E' && crossStrat != 'L');

    do {
        cout << "V. Мутация (A - Простая, F - Инверсия): ";
        cin >> mutatStrat;
        mutatStrat = toupper(mutatStrat);
    } while (mutatStrat != 'A' && mutatStrat != 'F');
    cout << "--------------------------------------------------" << endl << endl;

    vector<Individual> population = createPopulation(populationSize, initStrat);

    cout << "Начальная популяция:" << endl;
    cout << "--------------------------------------------------------------" << endl;
    cout << left << setw(14) << "Номер" << setw(10) << "x" << setw(26) << "Целевая функция f(x)" << "Хромосома" << endl;
    cout << "--------------------------------------------------------------" << endl;

    for (int i = 0; i < population.size(); i++) {
        cout << left
            << "Особь " << setw(2) << i << setw(5) << ""
            << setw(10) << population[i].x
            << setw(26) << population[i].targetFunction;

        for (int j = 0; j < CHROMOSOME_LENGTH; j++) {
            cout << population[i].chromosome[j];
        }
        cout << endl;
    }
    cout << "--------------------------------------------------------------" << endl << endl;

    uniform_real_distribution<> probDist(0.0, 1.0);


    ofstream csvFile("ga_dynamicL.csv");
    csvFile.imbue(locale("russian"));
    csvFile << "Generation;BestFitness;AvgFitness\n"; 

    double sumInit = 0;
    for (const auto& ind : population) 
        sumInit += ind.targetFunction;
    csvFile <<"0;" << population[0].targetFunction << ";" << (sumInit / population.size()) << "\n";

    for (int g = 0; g < generations; ++g) {
        pair<int, int> parentIdx = selectParents(population, selectStrat);

        vector<bool> p1_chrom = population[parentIdx.first].chromosome;
        vector<bool> p2_chrom = population[parentIdx.second].chromosome;

        vector<bool> child1_chrom;
        vector<bool> child2_chrom;

        if (probDist(gen) <= crossoverProbability) {
            auto kids = applyCrossover(p1_chrom, p2_chrom, crossStrat);
            child1_chrom = kids.first;
            child2_chrom = kids.second;
        }
        else {
            child1_chrom = p1_chrom;
            child2_chrom = p2_chrom;
        }

        if (probDist(gen) <= mutationProbability)
            applyMutation(child1_chrom, mutatStrat);
        if (probDist(gen) <= mutationProbability)
            applyMutation(child2_chrom, mutatStrat);

        vector<Individual> children(2);
        children[0].chromosome = child1_chrom;
        children[1].chromosome = child2_chrom;
        evaluate(children[0]);
        evaluate(children[1]);

        selectSurvivalElite(population, children);



        double sumFitness = 0;
        for (const auto& ind : population) {
            sumFitness += ind.targetFunction;
        }
        double avgFitness = sumFitness / population.size();
        csvFile << g+1 << ";" << population[0].targetFunction << ";" << avgFitness << "\n";
    }

    csvFile.close();

    cout << "Итоговая популяция после " << generations << " поколений:" << endl;
    cout << "--------------------------------------------------------------" << endl;
    cout << left << setw(14) << "Номер" << setw(10) << "x" << setw(26) << "Целевая функция f(x)" << "Хромосома" << endl;
    cout << "--------------------------------------------------------------" << endl;

    for (int i = 0; i < population.size(); i++) {
        cout << left
            << "Особь " << setw(2) << i << setw(5) << ""
            << setw(10) << population[i].x
            << setw(26) << population[i].targetFunction;

        for (int j = 0; j < CHROMOSOME_LENGTH; j++) {
            cout << population[i].chromosome[j];
        }
        cout << endl;
    }
    cout << "--------------------------------------------------------------" << endl;

    cout << "\nЛучшее найденное решение:" << endl;
    cout << "Оптимальное x = " << population[0].x << endl;
    cout << "Минимум функции = " << population[0].targetFunction << endl;

}