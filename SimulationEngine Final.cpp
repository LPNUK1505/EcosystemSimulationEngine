#include <iostream>
#include <string>
#include <limits>
#include <cstdint>
#include <vector>
#include <memory>
#include <random>
#include <algorithm>
#include <chrono>

//Ecosystem Simulation Engine

//NOTE: this submission uses extensive inline code comments as my c++ and oop skills developed throughout the project
//as there is no development log for this project, the comments document the progression from my original procedural design to the final object oriented design
//previous versions did not use OOP principles well enough and so this final version has been retooled, reflecting my development
//refactoring completed with AI guidance - see transparency statement in documentation.

struct Config
{
	int worldSize = 30; //NxN grid, worldSize is N
	int ticks = 1000; //Number of simulation steps, something happens each step

	int seed = 1234; //RNG seed to be able to reproduce simulation

	int initialPlants = 400; //Number of cells with plants in on start
	int initialHerbivores = 50; //Number of herbivores at start

	int herbivoreStartEnergy = 20; //Starting energy for herbivores
	int herbivoreEatGain = 10; //How much energy is gained by eating plants
	int herbivoreMaxEnergy = 40;
	int herbivoreReproduceThreshold = 28; //must have at least x energy to reproduce
	int herbivoreReproduceCost = 14; //energy spent to create offspring
	double herbivoreReproduceProbability = 0.15; //chance per tick if energy is met
	double minPlantsPerHerbivoreToBreed = 4.0;
	int herbivoreBaseMetabolismCost = 1; //How much energy is lost each tick
	int herbivoreMoveCost = 1; //Energy lost by movement

	double regrowProbability = 0.06; //Chance that a plant grows in a cell. ensures a balanced ecosystem, too low = collapse

	int printEvery = 100; //Prints summary every tick

	//same paras as before, carnivores were added later in project
	int initialCarnivores = 5;

	//design choice for carnivorestartenergy, higher base energy due to them moving more to hunt
	int carnivoreStartEnergy = 40;
	int carnivoreMaxEnergy = 80;
	int carnivoreBaseMetabolismCost = 2;
	int carnivoreReproduceThreshold = 55;
	int carnivoreReproduceCost = 26;
	double carnivoreReproduceProbability = 0.1;
	double minPreyPerCarnivoreToBreed = 8.0;
	int carnivoreMoveCost = 1;
	double carnivoreAttackSuccess = 0.40;
};

struct Position
{
	int x = 0;
	int y = 0;

	//operator overloading for Position. makes Position behave like an actual mathematical vector, previous versions were less clear
	//e.g. previous versions handled this by manually adding x and y components at each usage, making previous code more verbose
	//this version is clearer as position arithmetic is defined once and re used
	Position operator+(const Position& other) const
	{
		return Position{ x + other.x, y + other.y };
	}

	bool operator==(const Position& other) const
	{
		return x == other.x && y == other.y;
	}

	bool operator!=(const Position& other) const
	{
		return !(*this == other);
	}
};

//forward declaration
//previous versions did not use encapsulation well enough. I retooled this section to better display encapsulation and polymorphism
//in the previous versions I used structs for my animals and so did not need to refer to world, world came after and did everything to the animals.
//in the submitted version moves animal behaviour definition into the animal classes themselves, which world then utilises polymorphically through virtual function calls
class World;

//abstract base class for all animals
//previous versions had seperate structs for animals
//i decided to retool this into a class with inheritable subclasses to demonstrate OOP better
class Animal
{
protected:
	Position pos;
	int energy;

public:
	Animal(const Position& p, int e) : pos(p), energy(e) {}
	virtual ~Animal() = default;

	//virtual functions for polymorphism
	virtual void Move(World& world) = 0;
	virtual void Metabolize(const Config& cfg) = 0;
	virtual std::unique_ptr<Animal> TryReproduce(World& world) = 0;
	virtual void Eat(World& world, int& killsThisTick, std::vector<bool>& eaten) = 0;
	virtual const char* GetTypeName() const = 0;

	//common interface
	Position GetPosition() const { return pos; }
	int GetEnergy() const { return energy; }
	void SetPosition(const Position& p) { pos = p; }
	void ModifyEnergy(int delta) { energy += delta; }
	bool IsAlive() const { return energy > 0; }

	//clamp energy to maximum
	void ClampEnergy(int maxEnergy)
	{
		if (energy > maxEnergy)
			energy = maxEnergy;
	}

	//operator overloading for output
	friend std::ostream& operator<<(std::ostream& os, const Animal& a)
	{
		os << a.GetTypeName() << " at (" << a.pos.x << "," << a.pos.y
			<< ") with energy " << a.energy;
		return os;
	}
};

class Herbivore : public Animal
{
public:
	Herbivore(const Position& p, int e) : Animal(p, e) {}

	void Move(World& world) override;
	void Metabolize(const Config& cfg) override;
	std::unique_ptr<Animal> TryReproduce(World& world) override;
	void Eat(World& world, int& killsThisTick, std::vector<bool>& eaten) override;
	const char* GetTypeName() const override { return "Herbivore"; }
};

class Carnivore : public Animal
{
private:
	bool ateThisTick = false;

public:
	Carnivore(const Position& p, int e) : Animal(p, e) {}

	void Move(World& world) override;
	void Metabolize(const Config& cfg) override;
	std::unique_ptr<Animal> TryReproduce(World& world) override;
	void Eat(World& world, int& killsThisTick, std::vector<bool>& eaten) override;
	const char* GetTypeName() const override { return "Carnivore"; }

	bool AteThisTick() const { return ateThisTick; }
	void ResetAteFlag() { ateThisTick = false; }

private:
	Position FindPreyDirection(World& world);
};

//reads an inputted int, validates it
int ReadIntInRange(const std::string& prompt, int minValue, int maxValue, int defaultValue)
{
	while (true)
	{
		std::cout << prompt << " [" << minValue << "-" << maxValue << "]" << " (default " << defaultValue << "): ";

		std::string line;
		std::getline(std::cin, line);

		if (line.empty())
			return defaultValue;

		try
		{
			int value = std::stoi(line);
			if (value < minValue || value > maxValue)
			{
				std::cout << " Please enter a value between " << minValue << " and " << maxValue << ".\n";

				continue;
			}

			return value;
		}
		catch (...)
		{
			std::cout << " Invalid input. Please enter a whole number.\n";
		}
	}
}

//same as prev function, instead is reading double
double ReadDoubleInRange(const std::string& prompt, double minValue, double maxValue, double defaultValue)
{
	while (true)
	{
		std::cout << prompt << " [" << minValue << "-" << maxValue << "]"
			<< " (default " << defaultValue << "): ";

		std::string line;
		std::getline(std::cin, line);

		if (line.empty())
			return defaultValue;

		try
		{
			double value = std::stod(line);
			if (value < minValue || value > maxValue)
			{
				std::cout << "  Please enter a value between " << minValue
					<< " and " << maxValue << ".\n";
				continue;
			}
			return value;
		}
		catch (...)
		{
			std::cout << "  Invalid input. Please enter a number.\n";
		}
	}
}

int GenerateRandomSeed()
{
	//use current time as seed source
	auto now = std::chrono::high_resolution_clock::now();
	auto duration = now.time_since_epoch();
	auto millis = std::chrono::duration_cast<std::chrono::milliseconds>(duration).count();

	//mix with random_device for extra randomness
	std::random_device rd;
	return static_cast<int>((millis ^ rd()) & 0x7FFFFFFF);  //keep positive
}

Config ReadConfigFromUser()
{
	Config cfg;

	std::cout << "Ecosystem Simulation\n";
	std::cout << "Press ENTER to accept defaults.\n\n";

	cfg.worldSize = ReadIntInRange("World size N (grid is NxN)", 5, 200, cfg.worldSize);
	cfg.ticks = ReadIntInRange("Number of ticks to simulate", 1, 1000000, cfg.ticks);
	std::cout << "RNG seed (reproducible runs) [0-2147483647] (default " << cfg.seed << ")\n";
	std::cout << "  Enter a number, or type 'random' for random seed: ";

	std::string line;
	std::getline(std::cin, line);

	if (line.empty())
	{
		cfg.seed = cfg.seed;  // Use default
	}
	else if (line == "random" || line == "r")
	{
		cfg.seed = GenerateRandomSeed();
		std::cout << "  Generated random seed: " << cfg.seed << "\n";
	}
	else
	{
		try
		{
			int value = std::stoi(line);
			if (value < 0 || value > 2'147'483'647)
			{
				std::cout << "  Out of range, using default.\n";
				cfg.seed = cfg.seed;
			}
			else
			{
				cfg.seed = value;
			}
		}
		catch (...)
		{
			std::cout << "  Invalid input, using default.\n";
			cfg.seed = cfg.seed;
		}
	}

	int maxCells = cfg.worldSize * cfg.worldSize;

	cfg.initialPlants = ReadIntInRange("Initial number of plants", 0, maxCells, cfg.initialPlants);
	cfg.initialHerbivores = ReadIntInRange("Initial number of herbivores", 0, maxCells, cfg.initialHerbivores);

	cfg.herbivoreStartEnergy = ReadIntInRange("Starting energy per herbivore", 1, 1'000'000, cfg.herbivoreStartEnergy);
	cfg.herbivoreEatGain = ReadIntInRange("Energy gained from eating a plant", 0, 1'000'000, cfg.herbivoreEatGain);
	cfg.herbivoreMaxEnergy = ReadIntInRange("Maximum Herbivore Energy", 1, 1'000'000, cfg.herbivoreMaxEnergy);
	cfg.herbivoreReproduceThreshold = ReadIntInRange("Herbivore reproduce energy threshold", 1, 1'000'000, cfg.herbivoreReproduceThreshold);
	cfg.herbivoreReproduceCost = ReadIntInRange("Herbivore reproduce energy cost", 0, 1'000'000, cfg.herbivoreReproduceCost);
	cfg.herbivoreReproduceProbability = ReadDoubleInRange("Herbivore reproduce probability", 0.0, 1.0, cfg.herbivoreReproduceProbability);
	cfg.minPlantsPerHerbivoreToBreed = ReadDoubleInRange("Minimum plants to herbivore ratio to allow breeding", 0.0, 100.0, cfg.minPlantsPerHerbivoreToBreed);
	cfg.herbivoreBaseMetabolismCost = ReadIntInRange("Base metabolism cost per tick", 0, 1'000'000, cfg.herbivoreBaseMetabolismCost);
	cfg.herbivoreMoveCost = ReadIntInRange("Extra cost when moving", 0, 1'000'000, cfg.herbivoreMoveCost);

	cfg.regrowProbability = ReadDoubleInRange("Plant regrowth probability per empty cell per tick", 0.0, 1.0, cfg.regrowProbability);

	cfg.initialCarnivores = ReadIntInRange("Initial number of carnivores", 0, maxCells, cfg.initialCarnivores);
	cfg.carnivoreStartEnergy = ReadIntInRange("Starting energy per carnivore", 1, 1'000'000, cfg.carnivoreStartEnergy);
	cfg.carnivoreMaxEnergy = ReadIntInRange("Carnivore max energy", 1, 1'000'000, cfg.carnivoreMaxEnergy);
	cfg.carnivoreBaseMetabolismCost = ReadIntInRange("Carnivore base metabolism cost per tick", 0, 1'000'000, cfg.carnivoreBaseMetabolismCost);
	cfg.carnivoreReproduceThreshold = ReadIntInRange("Carnivore reproduce energy threshold", 1, 1'000'000, cfg.carnivoreReproduceThreshold);
	cfg.carnivoreReproduceCost = ReadIntInRange("Carnivore reproduce energy cost", 0, 1'000'000, cfg.carnivoreReproduceCost);
	cfg.carnivoreReproduceProbability = ReadDoubleInRange("Carnivore reproduce probability", 0.0, 1.0, cfg.carnivoreReproduceProbability);
	cfg.minPreyPerCarnivoreToBreed = ReadDoubleInRange("Minimum prey to carnivore ratio to allow breeding", 0.0, 100.0, cfg.minPreyPerCarnivoreToBreed);
	cfg.carnivoreMoveCost = ReadIntInRange("Carnivore move cost (if moved)", 0, 1'000'000, cfg.carnivoreMoveCost);
	cfg.carnivoreAttackSuccess = ReadDoubleInRange("Carnivore attack success", 0, 1, cfg.carnivoreAttackSuccess);

	cfg.printEvery = ReadIntInRange("Print summary every N ticks", 1, 1'000'000, cfg.printEvery);

	std::cout << "\nConfiguration loaded.\n\n";
	return cfg;
}

void PrintConfig(const Config& cfg)
{
	std::cout << "----- Config -----\n";
	std::cout << "World: " << cfg.worldSize << "x" << cfg.worldSize << "\n";
	std::cout << "Ticks: " << cfg.ticks << "\n";
	std::cout << "Seed: " << cfg.seed << "\n";
	std::cout << "Initial plants: " << cfg.initialPlants << "\n";
	std::cout << "Initial herbivores: " << cfg.initialHerbivores << "\n";
	std::cout << "Start energy: " << cfg.herbivoreStartEnergy << "\n";
	std::cout << "Eat gain: " << cfg.herbivoreEatGain << "\n";
	std::cout << "Herbivore max energy: " << cfg.herbivoreMaxEnergy << "\n";
	std::cout << "Herbivore reproduce threshold: " << cfg.herbivoreReproduceThreshold << "\n";
	std::cout << "Herbivore reproduce cost: " << cfg.herbivoreReproduceCost << "\n";
	std::cout << "Herbivore reproduce probability: " << cfg.herbivoreReproduceProbability << "\n";
	std::cout << "Minimum plant to herbivore ratio for breeding" << cfg.minPlantsPerHerbivoreToBreed << "\n";
	std::cout << "Base metabolism cost: " << cfg.herbivoreBaseMetabolismCost << "\n";
	std::cout << "Move cost: " << cfg.herbivoreMoveCost << "\n";
	std::cout << "Regrow probability: " << cfg.regrowProbability << "\n";
	std::cout << "Initial carnivores: " << cfg.initialCarnivores << "\n";
	std::cout << "Carnivore start energy: " << cfg.carnivoreStartEnergy << "\n";
	std::cout << "Carnivore max energy: " << cfg.carnivoreMaxEnergy << "\n";
	std::cout << "Carnivore base metabolism cost: " << cfg.carnivoreBaseMetabolismCost << "\n";
	std::cout << "Carnivore reproduce threshold: " << cfg.carnivoreReproduceThreshold << "\n";
	std::cout << "Carnivore reproduce cost: " << cfg.carnivoreReproduceCost << "\n";
	std::cout << "Carnivore reproduce probability: " << cfg.carnivoreReproduceProbability << "\n";
	std::cout << "Minimum prey to carnivore ratio for breeding" << cfg.minPreyPerCarnivoreToBreed << "\n";
	std::cout << "Carnivore move cost: " << cfg.carnivoreMoveCost << "\n";
	std::cout << "Carnivore attack success: " << cfg.carnivoreAttackSuccess << "\n";
	std::cout << "Print every: " << cfg.printEvery << "\n";
	std::cout << "------------------\n\n";
}

//helper function to provide index for animal pos
int Index(int x, int y, int size)
{
	return y * size + x;
}

class World
{
private:
	Config cfg;
	std::mt19937 rng;

	//plants are 1 or 0. 8 bit int to save memory
	std::vector<std::uint8_t> plants;

	//polymorphic collection using smart pointers
	//previous versions used seperate vectors, one for herbivore and one for carnivore
	//retooled to a single vector of unique_ptr<animal> to demonstrate smart pointers for better memory management
	std::vector<std::unique_ptr<Animal>> animals; 

public:
	//world constructor
	World(const Config& config)
		: cfg(config),
		rng(static_cast<std::mt19937::result_type>(cfg.seed)),
		plants(cfg.worldSize* cfg.worldSize, 0)
	{
	}

	const Config& GetConfig() const { return cfg; }
	std::mt19937& GetRNG() { return rng; }

	void InitPlantsRandom()
	{
		const int cells = cfg.worldSize * cfg.worldSize;
		std::uniform_int_distribution<int> dist(0, cells - 1); //evenly distributes integers using mt19937

		int placed = 0;
		while (placed < cfg.initialPlants)
		{
			int i = dist(rng);
			if (plants[i] == 0)
			{
				plants[i] = 1;
				placed++;
			}
		}
	}

	void InitHerbivoresRandom()
	{
		std::uniform_int_distribution<int> dist(0, cfg.worldSize - 1);

		for (int i = 0; i < cfg.initialHerbivores; i++)
		{
			Position p{ dist(rng), dist(rng) };
			animals.push_back(std::make_unique<Herbivore>(p, cfg.herbivoreStartEnergy));
		}
	}

	void InitCarnivoresRandom()
	{
		std::uniform_int_distribution<int> dist(0, cfg.worldSize - 1);

		for (int i = 0; i < cfg.initialCarnivores; ++i)
		{
			Position p{ dist(rng), dist(rng) };
			animals.push_back(std::make_unique<Carnivore>(p, cfg.carnivoreStartEnergy));
		}
	}

	int CountPlants() const
	{
		int count = 0;
		for (std::uint8_t p : plants)
		{
			count += (p != 0);
		}
		return count;
	}

	//runtime type identification using dynamic_cast
	//previous versions did not require this due to the previously mentioned seperate vectors
	//now i have used dynamic cast to identify animal subtypes within the polymorphic pointer

	//both count helper functions here utilise lambda expressions 
	//i decided this because it is clearer to define the function in the place where it is used
	//also, it does not need any outside variables so lambda is appropriate here.
	int CountHerbivores() const
	{
		return std::count_if(animals.begin(), animals.end(),
			[](const std::unique_ptr<Animal>& a) {
				return dynamic_cast<Herbivore*>(a.get()) != nullptr;
			});
	}

	int CountCarnivores() const
	{
		return std::count_if(animals.begin(), animals.end(),
			[](const std::unique_ptr<Animal>& a) {
				return dynamic_cast<Carnivore*>(a.get()) != nullptr;
			});
	}

	void PrintInitialSummary() const
	{
		std::cout << "Initial world created.\n";
		std::cout << "Plants: " << CountPlants() << "\n";
		std::cout << "Herbivores: " << CountHerbivores() << "\n\n";
		std::cout << "Carnivores: " << CountCarnivores() << "\n";
	}

	//reproduction chance helper
	bool Chance(double probability)
	{
		std::bernoulli_distribution d(probability);
		return d(rng);
	}

	Position RandomStep()
	{
		//no move, n, e, s, w
		static const Position steps[5] = { {0,0}, {1,0}, {-1,0}, {0,1}, {0,-1} };
		std::uniform_int_distribution<int> d(0, 4);
		return steps[d(rng)];
	}

	//puts animal in new position
	Position ClampToWorld(Position p) const
	{
		if (p.x < 0) p.x = 0;
		if (p.y < 0) p.y = 0;
		if (p.x >= cfg.worldSize) p.x = cfg.worldSize - 1;
		if (p.y >= cfg.worldSize) p.y = cfg.worldSize - 1;
		return p;
	}

	bool HasPlant(const Position& pos) const
	{
		int idx = Index(pos.x, pos.y, cfg.worldSize);
		return plants[idx] != 0;
	}

	void RemovePlant(const Position& pos)
	{
		int idx = Index(pos.x, pos.y, cfg.worldSize);
		plants[idx] = 0;
	}

	//build herbivore density map for carnivore sensing
	std::vector<int> BuildHerbivoreMap() const
	{
		const int cells = cfg.worldSize * cfg.worldSize;
		std::vector<int> herbCount(cells, 0);

		for (const auto& animal : animals)
		{
			if (dynamic_cast<const Herbivore*>(animal.get()))
			{
				Position p = animal->GetPosition();
				int idx = Index(p.x, p.y, cfg.worldSize);
				herbCount[idx]++;
			}
		}

		return herbCount;
	}

	//build map of herbivore indices at each cell
	std::vector<std::vector<int>> BuildHerbivoreIndexMap() const
	{
		const int cells = cfg.worldSize * cfg.worldSize;
		std::vector<std::vector<int>> cellHerbs(cells);

		for (int i = 0; i < (int)animals.size(); ++i)
		{
			if (dynamic_cast<Herbivore*>(animals[i].get()))
			{
				Position p = animals[i]->GetPosition();
				int idx = Index(p.x, p.y, cfg.worldSize);
				cellHerbs[idx].push_back(i);
			}
		}

		return cellHerbs;
	}

	Animal* GetAnimal(int index)
	{
		return animals[index].get();
	}

	//this is the logic for each tick
	int Step()
	{
		int killsThisTick = 0; //kill count, helpful to debug
		const int cells = cfg.worldSize * cfg.worldSize;

		std::vector<std::unique_ptr<Animal>> newborns;

		//herb breeding gate, plants per herbivore
		const int herbCountNow = CountHerbivores();

		//count plants currently available
		int plantCountNow = CountPlants();

		const double plantsPerHerbivore =
			(herbCountNow > 0) ? (plantCountNow / static_cast<double>(herbCountNow)) : 0.0;

		const bool enoughPlantsToBreed = plantsPerHerbivore >= cfg.minPlantsPerHerbivoreToBreed;

		//track which herbivores get eaten this tick
		std::vector<bool> eaten(animals.size(), false);

		//reset carnivore ate flags
		for (auto& animal : animals)
		{
			if (Carnivore* c = dynamic_cast<Carnivore*>(animal.get()))
			{
				c->ResetAteFlag();
			}
		}

		//updates each animal polymorphically
		//previous versions had seperate loops for each animal type with duplicate logic
		//retooled to a single loop with polymorphic virtual function calls
		//each animal type implements the functions differently but world can call them through the animal class
		//if carnivore animal is found, code jumps to where the carnivore functions are found. vice versa with herbivore.
		for (auto& animal : animals)
		{
			//move
			animal->Move(*this);

			//eat
			animal->Eat(*this, killsThisTick, eaten);

			animal->Metabolize(cfg);

			//reproduction
			auto baby = animal->TryReproduce(*this);
			if (baby)
			{
				newborns.push_back(std::move(baby));
			}
		}

		//remove dead and add newborns
		{
			std::vector<std::unique_ptr<Animal>> survivors;
			survivors.reserve(animals.size() + newborns.size());

			for (auto& a : animals)
			{
				if (a->IsAlive() && !eaten[&a - &animals[0]])
				{
					survivors.push_back(std::move(a));
				}
			}

			for (auto& b : newborns)
			{
				if (b->IsAlive())
					survivors.push_back(std::move(b));
			}

			animals.swap(survivors);
		}

		//plant regrow
		std::bernoulli_distribution regrow(cfg.regrowProbability);
		for (int i = 0; i < cells; ++i)
		{
			if (plants[i] == 0 && regrow(rng))
			{
				plants[i] = 1;
			}
		}
		return killsThisTick;
	}

	//average energy of the herbivores, actually shows what is happening within simulation
	double AverageHerbivoreEnergy() const
	{
		long long total = 0;
		int count = 0;

		for (const auto& animal : animals)
		{
			if (dynamic_cast<const Herbivore*>(animal.get()))
			{
				total += animal->GetEnergy();
				count++;
			}
		}

		return count > 0 ? static_cast<double>(total) / count : 0.0;
	}

	//average energy of the carnivores
	double AverageCarnivoreEnergy() const
	{
		long long total = 0;
		int count = 0;

		for (const auto& animal : animals)
		{
			if (dynamic_cast<const Carnivore*>(animal.get()))
			{
				total += animal->GetEnergy();
				count++;
			}
		}

		return count > 0 ? static_cast<double>(total) / count : 0.0;
	}
};

//herbivore implementation
//encapsulated, herbivore owns and manages its own movement behaviour
//previous versions utilised the world class for all movement logic for both animal types
//this version uses each animal class to define its own behaviour
void Herbivore::Move(World& world)
{
	Position oldPos = pos;

	//move
	Position step = world.RandomStep();
	pos = world.ClampToWorld(Position{ pos.x + step.x, pos.y + step.y });

	//energy cost if move
	if (pos.x != oldPos.x || pos.y != oldPos.y)
	{
		energy -= world.GetConfig().herbivoreMoveCost;
	}
}

void Herbivore::Eat(World& world, int& killsThisTick, std::vector<bool>& eaten)
{
	//eat
	int idx = Index(pos.x, pos.y, world.GetConfig().worldSize);
	if (world.HasPlant(pos))
	{
		world.RemovePlant(pos);
		energy += world.GetConfig().herbivoreEatGain;
	}
}

void Herbivore::Metabolize(const Config& cfg)
{
	energy -= cfg.herbivoreBaseMetabolismCost;

	//clamps energy limit
	if (energy > cfg.herbivoreMaxEnergy)
	{
		energy = cfg.herbivoreMaxEnergy;
	}
}

std::unique_ptr<Animal> Herbivore::TryReproduce(World& world)
{
	const Config& cfg = world.GetConfig();

	int herbCountNow = world.CountHerbivores();
	int plantCountNow = world.CountPlants();

	const double plantsPerHerbivore =
		(herbCountNow > 0) ? (plantCountNow / static_cast<double>(herbCountNow)) : 0.0;

	const bool enoughPlantsToBreed = plantsPerHerbivore >= cfg.minPlantsPerHerbivoreToBreed;

	//reproduction
	if (enoughPlantsToBreed &&
		energy >= cfg.herbivoreReproduceThreshold &&
		energy > cfg.herbivoreReproduceCost &&
		world.Chance(cfg.herbivoreReproduceProbability))
	{
		energy -= cfg.herbivoreReproduceCost;

		//baby starts with energy spent by reproduction - first law of thermodynamics :p
		return std::make_unique<Herbivore>(pos, cfg.herbivoreReproduceCost);
	}

	return nullptr;
}

//carnivore implementation
//random movement behaviour was not sufficient to model predator hunting, this function allows hunters to "sense" herbivores and move towards them.
Position Carnivore::FindPreyDirection(World& world)
{
	const int r = 3; //vision radius
	const Config& cfg = world.GetConfig();
	auto herbCount = world.BuildHerbivoreMap();

	int bestDist = 9999;
	Position bestTarget = pos;
	bool found = false;

	for (int dy = -r; dy <= r; ++dy)
	{
		for (int dx = -r; dx <= r; ++dx)
		{
			int tx = pos.x + dx;
			int ty = pos.y + dy;
			if (tx < 0 || ty < 0 || tx >= cfg.worldSize || ty >= cfg.worldSize)
				continue;

			int idx = Index(tx, ty, cfg.worldSize);
			if (herbCount[idx] > 0)
			{
				int dist = std::abs(dx) + std::abs(dy); //manhattan distance
				if (dist < bestDist)
				{
					bestDist = dist;
					bestTarget = { tx, ty };
					found = true;
				}
			}
		}
	}

	if (!found || bestDist == 0)
		return world.RandomStep(); //no prey seen or already on prey cell

	Position step{ 0,0 };
	if (bestTarget.x > pos.x) step.x = 1;
	else if (bestTarget.x < pos.x) step.x = -1;
	else if (bestTarget.y > pos.y) step.y = 1;
	else if (bestTarget.y < pos.y) step.y = -1;

	return step;
}

void Carnivore::Move(World& world)
{
	Position oldPos = pos;

	Position step = FindPreyDirection(world);
	pos = world.ClampToWorld(Position{ pos.x + step.x, pos.y + step.y });

	if (pos.x != oldPos.x || pos.y != oldPos.y)
	{
		energy -= world.GetConfig().carnivoreMoveCost;
	}
}

void Carnivore::Eat(World& world, int& killsThisTick, std::vector<bool>& eaten)
{
	const Config& cfg = world.GetConfig();
	auto cellHerbs = world.BuildHerbivoreIndexMap();

	//hunting with relaxed capture rule: any herbivore in the 3x3 neighbourhood (includes diagonals)
	int preyIndex = -1;

	for (int dy = -1; dy <= 1 && preyIndex == -1; ++dy)
	{
		for (int dx = -1; dx <= 1 && preyIndex == -1; ++dx)
		{
			int tx = pos.x + dx;
			int ty = pos.y + dy;

			if (tx < 0 || ty < 0 || tx >= cfg.worldSize || ty >= cfg.worldSize)
				continue;

			int idx = Index(tx, ty, cfg.worldSize);
			auto& bucket = cellHerbs[idx];

			for (int hi : bucket)
			{
				if (!eaten[hi])
				{
					preyIndex = hi;
					break;
				}
			}
		}
	}

	if (preyIndex != -1 && world.Chance(cfg.carnivoreAttackSuccess))
	{
		eaten[preyIndex] = true;
		energy += world.GetAnimal(preyIndex)->GetEnergy();
		++killsThisTick;
		ateThisTick = true;

		//clamps max energy after eating
		if (energy > cfg.carnivoreMaxEnergy)
			energy = cfg.carnivoreMaxEnergy;
	}
}

void Carnivore::Metabolize(const Config& cfg)
{
	energy -= cfg.carnivoreBaseMetabolismCost;

	if (energy > cfg.carnivoreMaxEnergy)
	{
		energy = cfg.carnivoreMaxEnergy;
	}
}

std::unique_ptr<Animal> Carnivore::TryReproduce(World& world)
{
	const Config& cfg = world.GetConfig();

	const int herbCountNow = world.CountHerbivores();
	const int carnCountNow = world.CountCarnivores();

	const double preyPerCarnivore =
		(carnCountNow > 0) ? (herbCountNow / static_cast<double>(carnCountNow)) : 0.0;

	const bool enoughPreyToBreed = preyPerCarnivore >= cfg.minPreyPerCarnivoreToBreed;

	//carnivore reproduction: requires successful hunt AND sufficient prey density
	if (ateThisTick &&
		enoughPreyToBreed &&
		energy >= cfg.carnivoreReproduceThreshold &&
		energy > cfg.carnivoreReproduceCost &&
		world.Chance(cfg.carnivoreReproduceProbability))
	{
		energy -= cfg.carnivoreReproduceCost;

		return std::make_unique<Carnivore>(pos, cfg.carnivoreReproduceCost);
	}

	return nullptr;
}

int main()
{
	Config cfg = ReadConfigFromUser();
	PrintConfig(cfg);

	World world(cfg);
	world.InitPlantsRandom();
	world.InitHerbivoresRandom();
	world.InitCarnivoresRandom();
	world.PrintInitialSummary();

	//run the simulation
	for (int t = 1; t <= cfg.ticks; ++t)
	{
		int kills = world.Step();

		if (t % cfg.printEvery == 0)
		{
			std::cout << "Tick " << t
				<< " | Plants: " << world.CountPlants()
				<< " | Herbivores: " << world.CountHerbivores()
				<< " | Carnivores: " << world.CountCarnivores()
				<< " | AvgHerbEnergy: " << world.AverageHerbivoreEnergy()
				<< " | AvgCarnEnergy: " << world.AverageCarnivoreEnergy()
				<< " | Kills: " << kills
				<< "\n";
		}

		//stop if extinct
		if (world.CountHerbivores() == 0 || world.CountCarnivores() == 0)
		{
			std::cout << "All herbivores/carnivores extinct at tick " << t << ".\n";
			break;
		}
	}

	std::cout << "Press ENTER to exit...";
	std::string dummy;
	std::getline(std::cin, dummy);

	return 0;
}