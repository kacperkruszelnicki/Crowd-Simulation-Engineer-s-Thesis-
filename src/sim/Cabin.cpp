#include "sim/Cabin.hpp"
#include <algorithm>

void Cabin::build(const CabinConfig& config)
{
	config_ = config;
	seatsPerSide_ = std::clamp(config.seatsPerSide, 1, 4);
	const int S = seatsPerSide_;

	columns_.clear();
	rowNumbers_.clear();
	for (int g = 0; g < config.galleyColumns; ++g)
	{
		columns_.push_back(ColumnKind::Galley);
		rowNumbers_.push_back(0);
	}
	for (int r = 1; r <= config.rows; ++r)
	{
		columns_.push_back(ColumnKind::SeatRow);
		rowNumbers_.push_back(r);
		if (r == config.wingExitAfterRow && r < config.rows) {
			columns_.push_back(ColumnKind::ExitRow);
			rowNumbers_.push_back(0);
		}
	}
	for (int g = 0; g < config.galleyColumns; ++g) {
		columns_.push_back(ColumnKind::Galley);
		rowNumbers_.push_back(0);
	}

	width_ = static_cast<int>(columns_.size());
	height_ = 2 * S + 3;

	laneY_.assign(height_, 0.0f);
	const float halfAisle = config.aisleWidth * 0.5f;
	for (int l = 1; l <= S; ++l)
	{
		const int k = S + 1 - l;
		laneY_[l] = halfAisle + config.seatWidth * (k - 0.5f);
	}
	for (int l = S + 2; l <= 2 * S + 1; ++l) 
	{         
		const int k = l - (S + 1);
		laneY_[l] = -(halfAisle + config.seatWidth * (k - 0.5f));
	}
	const float wallY = halfAisle + config.seatWidth * S + 0.30f;
	laneY_[0] = wallY;
	laneY_[height_ - 1] = -wallY;

	types_.assign(cellCount(), CellType::Wall);
	centers_.assign(cellCount(), glm::vec2(0.0f));
	seats_.clear();
	for (int c = 0; c < width_; ++c)
	{
		for (int l = 0; l < height_; ++l)
		{
			const int cell = index(c, l);
			centers_[cell] = { columnX(c), laneY_[l] };
			if (l == 0 || l == height_ - 1)
			{
				continue;
			}
			if (columns_[c] == ColumnKind::SeatRow)
			{
				if (l == aisleLane())
				{
					types_[cell] = CellType::Aisle;
				}
				else
				{
					types_[cell] = CellType::Seat;
					seats_.push_back(cell);
				}
			}
			else
			{
				types_[cell] = CellType::Floor;
			}
		}
	}

	exits_.clear();
	const int front = 0, rear = width_ - 1;
	const int top = 0, bottom = height_ - 1;
	if (config.exitFrontLeft)  addExit("L1", front, bottom);
	if (config.exitFrontRight) addExit("R1", front, top);
	if (config.exitRearLeft)   addExit("L2", rear, bottom);
	if (config.exitRearRight)  addExit("R2", rear, top);
	for (int c = 0; c < width_; ++c)
	{
		if (columns_[c] != ColumnKind::ExitRow)
		{
			continue;
		}
		if (config.exitWingLeft) addExit("LW", c, bottom);
		if (config.exitWingRight) addExit("RW", c, top);
	}

	const float halfBody = wallY + 0.05f;
	fuselageMin_ = { columnX(0) - config.seatPitch * 0.5f, -halfBody };
	fuselageMax_ = { columnX(width_ - 1) + config.seatPitch * 0.5f, halfBody };
}

void Cabin::addExit(const char* name, int col, int lane) 
{
	const int cell = index(col, lane);
	types_[cell] = CellType::Exit;
	exits_.push_back({ name, cell });
}

bool Cabin::canMove(int from, int to, bool alongFuselage) const 
{
	const CellType a = types_[from], b = types_[to];
	if (a == CellType::Wall || b == CellType::Wall) // przez ścianę nie wolno
	{
		return false;
	}
	if (alongFuselage) // wzdłuż kadłuba tylko korytarzem i podłogą
	{
		const bool aWalk = a == CellType::Aisle || a == CellType::Floor;
		const bool bWalk = b == CellType::Aisle || b == CellType::Floor;
		return aWalk && bWalk;
	}
	return true;
}

glm::vec2 Cabin::cellSize(int cell) const 
{
	const int l = lane(cell);
	const float h = (l == aisleLane()) ? config_.aisleWidth : config_.seatWidth;
	return { config_.seatPitch, h };
}

char Cabin::seatLetter(int lane) const 
{
	const int S = seatsPerSide_;
	if (lane >= S + 2 && lane <= 2 * S + 1)
		return static_cast<char>('A' + (2 * S + 1 - lane));
	if (lane >= 1 && lane <= S)
		return static_cast<char>('A' + S + (S - lane));
	return 0;
}

