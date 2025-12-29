#include <SFML/Graphics.hpp>  
#include <vector>             
#include <random>             
#include <string>             
#include <iostream>           
#include <algorithm>          
#include <sstream>            

using namespace std;         


class Cell {
private:
    bool mine = false;      
    bool opened = false;    
    bool flagged = false; 
    int adj = 0;           

public:
    
    
    bool isMine() const { return mine; }                    
    bool isOpened() const { return opened; }               
    bool isFlagged() const { return flagged; }              
    int getAdjacentMines() const { return adj; }            
    
    
    void setMine(bool value) { mine = value; }              
    void setOpened(bool value) { opened = value; }        
    void setFlagged(bool value) { flagged = value; }        
    void setAdjacentMines(int value) { adj = value; }      
    
    
    void toggleFlag() { flagged = !flagged; }               
    void open() { opened = true; }                          
};


enum GameState { RUNNING, WON, LOST };  


class Game {
private:
    
    
    int cols = 9, rows = 9;        
    int totalMines;                
    int foundMines;                
    vector<Cell> grid;             
    GameState state = RUNNING;     
    bool generated = false;        

public:
    
    
    Game() { reset(); }  
    
    
    int getCols() const { return cols; }                    
    int getRows() const { return rows; }                    
    int getTotalMines() const { return totalMines; }        
    int getFoundMines() const { return foundMines; }        
    GameState getState() const { return state; }            
    const Cell& getCell(int x, int y) const { return grid[idx(x,y)]; }  

    
    void reset();                    
    void openCell(int x, int y);     
    void toggleFlag(int x, int y);   

private:
    
    
    
    
    inline int idx(int x, int y) const { return y * cols + x; }  
    inline bool inBounds(int x, int y) const { return x >= 0 && x < cols && y >= 0 && y < rows; }  
    
    
    void placeMinesAvoiding(int avoidX, int avoidY);  
    void floodFill(int sx, int sy);                   
    void revealAllMines();                            
    void computeFoundMines();                         
    void checkWinCondition();                         
    void debugShowMines();                            
};




void Game::debugShowMines() {
    cout << "Расположение мин:" << endl;  
    for(int y = 0; y < rows; ++y) {       
        for(int x = 0; x < cols; ++x) {   
            if(grid[idx(x,y)].isMine()) { 
                cout << "Mina в (" << x << "," << y << ") - флаг: " 
                     << (grid[idx(x,y)].isFlagged() ? "ДА" : "НЕТ") << endl;  
            }
        }
    }
    
    cout << "Флаги на не-минах:" << endl;  
    for(int y = 0; y < rows; ++y) {        
        for(int x = 0; x < cols; ++x) {    
            if(grid[idx(x,y)].isFlagged() && !grid[idx(x,y)].isMine()) {  
                cout << "Ложный флаг в (" << x << "," << y << ")" << endl;  
            }
        }
    }
}


void Game::reset() {
    
    random_device rd;        
    mt19937 gen(rd());       
    uniform_int_distribution<> minesDist(3, 10);  

    totalMines = minesDist(gen);           
    grid.assign(cols * rows, Cell());      
    state = RUNNING;                       
    generated = false;                     
    foundMines = 0;                        
    
    cout << "Новая игра! Мин: " << totalMines << endl;  
}


void Game::placeMinesAvoiding(int avoidX, int avoidY) {
    vector<int> positions;  

    
    for (int y = 0; y < rows; ++y) {          
        for(int x = 0; x < cols; ++x) {       
            bool avoid = false;               
            
            
            for(int oy = -1; oy <= 1; ++oy) {           
                for(int ox = -1; ox <= 1; ++ox) {       
                    if (x == avoidX + ox && y == avoidY + oy) avoid = true;  
                }
            }

            if (!avoid) positions.push_back(idx(x,y));  
        }
    }

    
    random_device rd;        
    mt19937 g(rd());         
    shuffle(positions.begin(), positions.end(), g);  
    int place = min(totalMines, (int)positions.size());  

    
    for (int i = 0; i < place; ++i) {                   
        grid[positions[i]].setMine(true);               
    }

    
    
    for (int y = 0; y < rows; ++y) {                    
        for(int x = 0; x < cols; ++x) {                 
            int adjacentMines = 0;                      
            
            
            for(int dy = -1; dy <= 1; ++dy) {           
                for(int dx = -1; dx <= 1; ++dx) {       
                    if (dx == 0 && dy == 0) continue;   
                    
                    int nx = x + dx, ny = y + dy;       
                    if (inBounds(nx, ny) && grid[idx(nx, ny)].isMine()) {  
                        ++adjacentMines;                
                    }
                }
            }
            grid[idx(x,y)].setAdjacentMines(adjacentMines);  
        }
    }

    generated = true;  
    cout << "Поле сгенерировано с " << totalMines << " минами" << endl;  
}


void Game::openCell(int x, int y) {
    
    if (!inBounds(x, y) || state != RUNNING) return;  
    
    Cell& cell = grid[idx(x,y)];                      
    if (cell.isOpened() || cell.isFlagged()) return;  

    if (!generated) {                                 
        cout << "Первое нажатие! Генерация поля..." << endl;  
        placeMinesAvoiding(x, y);                     
    }

    cell.open();  

    if (cell.isMine()) {                  
        cout << "ПОРАЖЕНИЕ! Нажата мина в (" << x << "," << y << ")" << endl;  
        state = LOST;                     
        revealAllMines();                 
        computeFoundMines();              
        return;                           
    }

    if (cell.getAdjacentMines() == 0) {   
        floodFill(x, y);                  
    }

    checkWinCondition();  
}


void Game::floodFill(int sx, int sy) {
    
    vector<sf::Vector2i> stack{{sx, sy}};  

    for(size_t i = 0; i < stack.size(); ++i) {  
        auto p = stack[i];                      

        for(int dy = -1; dy <= 1; ++dy) {       
            for(int dx = -1; dx <= 1; ++dx) {   
                int nx = p.x + dx, ny = p.y + dy;  
                if (!inBounds(nx, ny)) continue;   
                
                Cell& neighbor = grid[idx(nx, ny)];  
                if (!neighbor.isOpened() && !neighbor.isFlagged()) {  
                    neighbor.open();              
                    if (neighbor.getAdjacentMines() == 0 && !neighbor.isMine()) {  
                        stack.push_back({nx, ny});  
                    }
                }
            }
        }
    }
}


void Game::toggleFlag(int x, int y) {
    if (!inBounds(x, y) || state != RUNNING) return;  
    
    Cell& cell = grid[idx(x,y)];                      
    if (cell.isOpened()) return;                      

    cell.toggleFlag();         
    computeFoundMines();       
    
    cout << "Флаг в (" << x << "," << y << "). Найдено мин: " << foundMines << "/" << totalMines << endl;  
    
    if (foundMines == totalMines && state == RUNNING) {  
        cout << "Найдены все флаги, но победа не наступает. Отладочная информация:" << endl;
        debugShowMines();      
    }
    
    checkWinCondition();       
}


void Game::revealAllMines() {
    for(auto& cell : grid) {                    
        if(cell.isMine()) cell.setOpened(true); 
    }
}


void Game::computeFoundMines() {
    int count = 0;                              
    for(auto& cell : grid) {                    
        if(cell.isFlagged() && cell.isMine()) ++count;  
    }
    foundMines = count;                         
}


void Game::checkWinCondition() {
    if (state != RUNNING) return;  
    
    
    bool allNonMinesOpened = true;  
    int nonMineCells = 0;           
    
    for(auto& cell : grid) {        
        if (!cell.isMine()) {       
            nonMineCells++;         
            if (!cell.isOpened()) { 
                allNonMinesOpened = false;  
            }
        }
    }

    
    bool allMinesCorrectlyFlagged = true;  
    int correctFlags = 0;                  
    
    for(auto& cell : grid) {               
        if (cell.isMine() && !cell.isFlagged()) {  
            allMinesCorrectlyFlagged = false;      
        }
        if (cell.isFlagged() && !cell.isMine()) {  
            allMinesCorrectlyFlagged = false;      
        }
        if (cell.isFlagged() && cell.isMine()) {   
            correctFlags++;                        
        }
    }

    
    cout << "Проверка победы: не-мин клеток: " << nonMineCells
         << ", правильных флагов: " << correctFlags << "/" << totalMines
         << ", все не-мины открыты: " << allNonMinesOpened 
         << ", все мины отмечены: " << allMinesCorrectlyFlagged << endl;

    if(allNonMinesOpened || allMinesCorrectlyFlagged) {  
        state = WON;              
        revealAllMines();         
        computeFoundMines();      
        cout << "=== ПОБЕДА! ===" << endl;  
    }
}



class NumberRenderer {
public:
    
    static void draw(sf::RenderWindow& window, int number, float x, float y, float size) {
        sf::Color color = getColorForNumber(number);  
        float cellCenter = size / 2;                  

        
        if (number == 1) {
            
            sf::RectangleShape line1(sf::Vector2f(3, size-10));  
            line1.setFillColor(color);                           
            line1.setPosition(sf::Vector2f(x + cellCenter - 1.5f, y + 5));  
            window.draw(line1);                                  
        }
        else if (number == 2) {
            
            sf::RectangleShape line2a(sf::Vector2f(size-10, 3));  
            line2a.setFillColor(color);
            line2a.setPosition(sf::Vector2f(x + 5, y + 5));
            window.draw(line2a);

            sf::RectangleShape line2b(sf::Vector2f(3, size/2-5));  
            line2b.setFillColor(color);
            line2b.setPosition(sf::Vector2f(x + size - 8, y + 5));
            window.draw(line2b);

            sf::RectangleShape line2c(sf::Vector2f(size-10, 3));  
            line2c.setFillColor(color);
            line2c.setPosition(sf::Vector2f(x + 5, y + cellCenter));
            window.draw(line2c);

            sf::RectangleShape line2d(sf::Vector2f(3, size/2-5));  
            line2d.setFillColor(color);
            line2d.setPosition(sf::Vector2f(x + 5, y + cellCenter));
            window.draw(line2d);

            sf::RectangleShape line2e(sf::Vector2f(size-10, 3));  
            line2e.setFillColor(color);
            line2e.setPosition(sf::Vector2f(x + 5, y + size - 8));
            window.draw(line2e);
        }
        else {
            
            sf::RectangleShape bg(sf::Vector2f(size-10, size-10));  
            bg.setFillColor(sf::Color::White);                      
            bg.setPosition(sf::Vector2f(x + 5, y + 5));             
            window.draw(bg);                                        

            sf::RectangleShape numRect(sf::Vector2f(size-15, 3));   
            numRect.setFillColor(color);                            
            numRect.setPosition(sf::Vector2f(x + 7, y + cellCenter));  
            window.draw(numRect);                                   

            if (number > 3) {
                sf::RectangleShape vertLine(sf::Vector2f(3, size-15));  
                vertLine.setFillColor(color);                       
                vertLine.setPosition(sf::Vector2f(x + cellCenter - 1.5f, y + 7));  
                window.draw(vertLine);                              
            }
        }
    }

private:
    
    
    static sf::Color getColorForNumber(int number) {
        switch(number) {  
            case 1: return sf::Color::Blue;        
            case 2: return sf::Color(0,128,0);     
            case 3: return sf::Color::Red;         
            case 4: return sf::Color(0,0,128);     
            case 5: return sf::Color(128,0,0);     
            case 6: return sf::Color(0,128,128);   
            case 7: return sf::Color::Black;       
            case 8: return sf::Color(128,128,128); 
            default: return sf::Color::Black;      
        }
    }
};


int main() {
    
    const int tileSize = 32;          
    const int cols = 9, rows = 9;     
    const int width = cols * tileSize;        
    const int height = rows * tileSize + 60;  

    
    sf::RenderWindow window(sf::VideoMode(sf::Vector2u(width, height)), "Minesweeper OOP");  
    window.setFramerateLimit(60);     

    Game game;  
    
    sf::Font font;        
    bool fontLoaded = false;  
    
    
    vector<string> fontPaths = {
        "/System/Library/Fonts/Arial.ttf",    
        "/Library/Fonts/Arial.ttf",           
        "/System/Library/Fonts/Tahoma.ttf",   
        "/System/Library/Fonts/Helvetica.ttf" 
    };
    
    
    for (const auto& path : fontPaths) {      
        if (font.openFromFile(path)) {        
            fontLoaded = true;                
            cout << "Шрифт загружен: " << path << endl;  
            break;                            
        }
    }
    
    if (!fontLoaded) {  
        cout << "ОШИБКА: Не удалось загрузить шрифт! Текст не будет отображаться." << endl;  
    }

    
    while(window.isOpen()) {  
        
        auto event = window.pollEvent();  
        while (event.has_value()) {       
            if (event->is<sf::Event::Closed>()) window.close();  

            if (const auto* keyEvent = event->getIf<sf::Event::KeyPressed>()) {  
                if (keyEvent->scancode == sf::Keyboard::Scan::Escape) window.close();  
                if (keyEvent->scancode == sf::Keyboard::Scan::R) {    
                    game.reset();        
                    cout << "--- НОВАЯ ИГРА ---" << endl;  
                }
            }

            
            if (const auto* mouseEvent = event->getIf<sf::Event::MouseButtonPressed>()) {
                int mx = mouseEvent->position.x / tileSize;  
                int my = mouseEvent->position.y / tileSize;  

                if(my >= 0 && my < rows) {  
                    if (mouseEvent->button == sf::Mouse::Button::Left) {  
                        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Scan::LShift)) {  
                            game.toggleFlag(mx, my);   
                        } else {
                            game.openCell(mx, my);     
                        }
                    } else if (mouseEvent->button == sf::Mouse::Button::Right) {  
                        game.toggleFlag(mx, my);       
                    }
                }
            }

            event = window.pollEvent();  
        }

        
        window.clear(sf::Color(192,192,192));  

        
        for(int y = 0; y < rows; ++y) {                    
            for(int x = 0; x < cols; ++x) {                
                const Cell& cell = game.getCell(x, y);     
                sf::RectangleShape rect(sf::Vector2f(tileSize-2, tileSize-2));  
                rect.setPosition(sf::Vector2f(x*tileSize+1, y*tileSize+1));     

                if(!cell.isOpened()) {  
                    
                    rect.setFillColor(sf::Color(192,192,192));  
                    rect.setOutlineThickness(2);                
                    rect.setOutlineColor(sf::Color(255,255,255));  
                    window.draw(rect);                          

                    
                    sf::RectangleShape darkShadow(sf::Vector2f(tileSize-4, tileSize-4));
                    darkShadow.setFillColor(sf::Color(128,128,128));  
                    darkShadow.setPosition(sf::Vector2f(x*tileSize+3, y*tileSize+3));  
                    window.draw(darkShadow);                   

                    
                    if(cell.isFlagged()) {                    
                        sf::RectangleShape pole(sf::Vector2f(2, tileSize-10));  
                        pole.setFillColor(sf::Color::Black);  
                        pole.setPosition(sf::Vector2f(x*tileSize+tileSize/2-1, y*tileSize+5));  
                        window.draw(pole);                    

                        sf::ConvexShape flag(3);             
                        flag.setPoint(0, sf::Vector2f(x*tileSize+tileSize/2, y*tileSize+7));   
                        flag.setPoint(1, sf::Vector2f(x*tileSize+tileSize/2, y*tileSize+17));  
                        flag.setPoint(2, sf::Vector2f(x*tileSize+tileSize-6, y*tileSize+12));  
                        flag.setFillColor(sf::Color::Red);    
                        window.draw(flag);                    
                    }
                }
                else {  
                    
                    rect.setFillColor(sf::Color(220,220,220));  
                    window.draw(rect);                          

                    if(cell.isMine()) {  
                        sf::CircleShape mineCircle(tileSize*0.3f);  
                        mineCircle.setFillColor(sf::Color::Black);  
                        mineCircle.setPosition(sf::Vector2f(x*tileSize+tileSize*0.2f, y*tileSize+tileSize*0.2f));  
                        window.draw(mineCircle);               
                    } else if(cell.getAdjacentMines() > 0) {  
                        NumberRenderer::draw(window, cell.getAdjacentMines(), x*tileSize, y*tileSize, tileSize);  
                    }
                }
            }
        }

        
        sf::RectangleShape statusBar(sf::Vector2f(width, 60));  
        statusBar.setFillColor(sf::Color(192,192,192));         
        statusBar.setPosition(sf::Vector2f(0, rows*tileSize));  
        window.draw(statusBar);                                 

        if (fontLoaded) {  
            string mainStatus;  
            GameState currentState = game.getState();  

            
            if (currentState == RUNNING) {
                mainStatus = "Найдено мин: " + to_string(game.getFoundMines()) + " / Всего: " + to_string(game.getTotalMines());
            } else if (currentState == WON) {
                mainStatus = "ПОБЕДА! Найдено " + to_string(game.getFoundMines()) + " из " + to_string(game.getTotalMines()) + " мин";
            } else if (currentState == LOST) {
                mainStatus = "ПОРАЖЕНИЕ! Найдено " + to_string(game.getFoundMines()) + " из " + to_string(game.getTotalMines()) + " мин";
            }

            sf::Text statusText(font, mainStatus, 20);  
            statusText.setFillColor(sf::Color::Black);  
            statusText.setPosition(sf::Vector2f(10, rows * tileSize + 10));  
            window.draw(statusText);                    

            string hint;  
            
            if (currentState == RUNNING) {
                hint = "ЛКМ - открыть, ПКМ - флаг, R - рестарт";
            } else {
                hint = "Нажми R, чтобы начать заново";
            }

            sf::Text hintText(font, hint, 16);  
            hintText.setFillColor(sf::Color::Black);  
            hintText.setPosition(sf::Vector2f(10, rows * tileSize + 35));  
            window.draw(hintText);                  
        } else {  
            
            for (int i = 0; i < game.getTotalMines(); i++) {  
                sf::CircleShape mineIndicator(8);  
                mineIndicator.setFillColor(sf::Color::Black);  
                mineIndicator.setPosition(sf::Vector2f(10 + i * 20, rows * tileSize + 15));  
                
                if (i < game.getFoundMines()) {  
                    mineIndicator.setOutlineThickness(2);        
                    mineIndicator.setOutlineColor(sf::Color::Green);  
                }
                window.draw(mineIndicator);  
            }
        }

        
        sf::Color statusColor;  
        GameState currentState = game.getState();  
        
        
        if(currentState == RUNNING) statusColor = sf::Color::Blue;     
        else if(currentState == WON) statusColor = sf::Color::Green;   
        else if(currentState == LOST) statusColor = sf::Color::Red;    

        sf::CircleShape statusIndicator(12);  
        statusIndicator.setFillColor(statusColor);  
        statusIndicator.setPosition(sf::Vector2f(width - 40, rows*tileSize + 18));  
        window.draw(statusIndicator);         

        
        window.display();  
    }

    return 0;  
}