#pragma once

class SaveSystem {
	static constexpr size_t MaxHistory = 500;

	GameContext& gc;
	GameContext initialState;
	std::vector<GameContext> undoStk;
	std::vector<GameContext> redoStk;

	void trimUndoHistory() {
		if (undoStk.size() > MaxHistory) {
			undoStk.erase(undoStk.begin());
		}
	}

public:
	explicit SaveSystem(GameContext& game) : gc(game) {}

	void save() {
		if (undoStk.empty()) {
			initialState = gc;
		}
		undoStk.push_back(gc);
		trimUndoHistory();
		redoStk.clear();
	}

	void undo() {
		if (undoStk.size() > 1) {
			redoStk.push_back(gc);
			undoStk.pop_back();
			gc = undoStk.back();
		}
	}

	void redo() {
		if (!redoStk.empty()) {
			gc = redoStk.back();
			redoStk.pop_back();
			undoStk.push_back(gc);
			trimUndoHistory();
		}
	}

	void reset() {
		gc = initialState;
		undoStk.clear();
		redoStk.clear();
		undoStk.push_back(gc);
	}
};