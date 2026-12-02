#pragma once 
#include <glm/glm.hpp>
#include <string>
#include <vector>

// Model kabiny jako siatka komórek (kolumny = rzędy, pasy = miejsca w poprzek kadłuba).
// Numer komórki: pas * szerokość + kolumna. Zasady ruchu i koszt przejścia: forEachNeighbor.

enum class CellType : unsigned char
{
	Wall,
	Seat,
	Aisle,
	Floor,
	Exit,
};

enum class ColumnKind : unsigned char { Galley, SeatRow, ExitRow};

struct CabinConfig
{
	int rows = 30;
	int seatsPerSide = 3;
	float seatPitch = 0.80f;
	float seatWidth = 0.46f;
	float aisleWidth = 0.50f;
	int galleyColumns = 2;
	int wingExitAfterRow = 12;

	bool exitFrontLeft = true;
	bool exitFrontRight = false;
	bool exitRearLeft = true;
	bool exitRearRight = false;
	bool exitWingLeft = false;
	bool exitWingRight = false;
};

struct ExitInfo
{
	std::string name;
	int cell = -1;
};

class Cabin
{
public:
	void build(const CabinConfig& config);

	int width() const { return width_; }
	int height() const { return height_; }
	int cellCount() const { return width_ * height_; }
	int index(int col, int lane) const { return lane * width_ + col; }   
	int col(int cell) const { return cell % width_; }
	int lane(int cell) const { return cell / width_; }
	int aisleLane() const { return seatsPerSide_ + 1; }

	CellType type(int cell) const { return types_[cell]; }
	ColumnKind columnKind(int col) const { return columns_[col]; }
	int rowNumber(int col) const { return rowNumbers_[col]; }
	char seatLetter(int lane) const;

	glm::vec2 center(int cell) const { return centers_[cell]; }
	glm::vec2 cellSize(int cell) const;
	float laneY(int lane) const { return laneY_[lane]; }
	float columnX(int col) const { return col * config_.seatPitch; }

	template <typename Visitor>
	void forEachNeighbor(int cell, Visitor&& visit) const // wspólne zasady ruchu dla A*, Dijkstry i BFS
	{
		const int c = col(cell), l = lane(cell);
		const int dc[4] = { 1, -1, 0, 0 }; // zmiana kolumny (wzdłuż kadłuba)
		const int dl[4] = { 0, 0, 1, -1 }; // zmiana pasa (w poprzek kadłuba)
		for (int k = 0; k < 4; ++k)
		{
			const int nc = c + dc[k], nl = l + dl[k];
			if (nc < 0 || nc >= width_ || nl < 0 || nl >= height_)
			{
				continue; // poza siatką

			}
			const int n = index(nc, nl);
			if (!canMove(cell, n, dc[k] != 0))
			{
				continue; // ruch zabroniony
			}
			visit(n, moveCost(cell, n));
		}
	}

	float moveCost(int from, int to) const
	{
		const float d = glm::length(centers_[to] - centers_[from]);
		return types_[to] == CellType::Seat ? d * seatPenalty : d; // wejście na fotel droższe (x2,5)
	}

	const std::vector<int>& seats() const { return seats_; }
	const std::vector<ExitInfo>& exits() const { return exits_; }
	const CabinConfig& config() const { return config_; }
	glm::vec2 fuselageMin() const { return fuselageMin_; }
	glm::vec2 fuselageMax() const { return fuselageMax_; }

	float seatPenalty = 2.5f;

private:
	bool canMove(int from, int to, bool alongFuselage) const;
	void addExit(const char* name, int col, int lane);

	CabinConfig config_;
	int width_ = 0, height_ = 0, seatsPerSide_ = 3;
	std::vector<CellType> types_;
	std::vector<glm::vec2> centers_;
	std::vector<ColumnKind> columns_;
	std::vector<int> rowNumbers_;
	std::vector<float> laneY_;
	std::vector<int> seats_;
	std::vector<ExitInfo> exits_;
	glm::vec2 fuselageMin_{ 0.0f }, fuselageMax_{ 0.0f };

}; 