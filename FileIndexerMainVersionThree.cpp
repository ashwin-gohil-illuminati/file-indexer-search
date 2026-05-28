#include <cstddef>
#include <filesystem>
#include <iterator>
#include <sys/types.h>
#include <dirent.h>
#include <string>
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>
#include <cctype>
#include <sstream>
#include <sys/stat.h>
#include <unordered_map>
using namespace std;

class FileIndexer {


private:
        // Minimal metadata structs
    struct FileMeta {
        std::string fullPath;   // full path (acts as the key)
        off_t size = 0;         // file size (bytes)
        time_t mtime = 0;       // last modification time
        time_t ctime = 0;       // inode change time (fallback creation time)
    };

    struct DirMeta {
        std::string fullPath;   // full directory path (trailing slash retained)
        time_t ctime = 0;       // inode change time (or fallback creation time)
    };

    string rootDirPath = "/home/illuminati/";
    map<int, vector<string>> mapDir;
    vector<string> TotalPathVector;
    map<char, pair<int,int>> indexMap;
    vector<string> vectorFile;
    bool containsDir = false;
    map<char, pair<int,int>> indexFileMap;
    std::vector<FileMeta> filesMeta;          // file metadata
    std::vector<DirMeta> dirsMeta;            // directory metadata
    std::unordered_map<std::string, std::vector<int>> dirNameIndex; // key: lower-case dir name, value: indices into dirsMeta

public:
    FileIndexer();
    ~FileIndexer();
    void firstPass();
    void getContentsCaller();
    void getContents(DIR *dstream, int mapIndex, int elementOfList);
    void mergeIndividualVectors();
    void clearTheMap();
    void sortThePathVector();
    static bool lexicalComparatorFunction(const string &path1, const string &path2);
    void createIndexMap();
    void displayAllFiles();
    static bool lexicalFileComparatorFunction(const string &path1, const string &path2);
    void sortTheFilePathVector();
    void createFileIndexMap();
    void interactiveSearchHybrid();
    void displayTotalDirectories();
    void printFilesMeta();
    void printDirsMeta();
    void printDirNameIndex();


};

FileIndexer::FileIndexer(){
    mapDir.insert({0, std::vector<std::string>{rootDirPath}});
}

FileIndexer::~FileIndexer(){
    cout << "Object destroyed " << endl;
}

void FileIndexer::firstPass(){
    struct dirent *fPtr;
    DIR *dstream;
    dstream = opendir(rootDirPath.c_str());
    while((fPtr = readdir(dstream)) != NULL){            
        if(fPtr->d_type == DT_DIR){
            string dirName = fPtr->d_name;
            if(dirName != "." && dirName != ".."){                    
                mapDir[1].push_back(rootDirPath + dirName + "/");  // ✅ simple
                containsDir = true;
            }
        }
    }
    closedir(dstream);
}

void FileIndexer::getContentsCaller(){
    DIR *dstream;
    for(int i=1; i < mapDir.size(); ++i){
        for(int j = 0; j < mapDir[i].size(); ++j){
            //cout<<"Paths: "<< i  << mapDir[i].at(j).c_str()<<endl;
            dstream = opendir(mapDir[i].at(j).c_str());                
            if(dstream != NULL){
                int mapIndex = i;
                int elementOfList = j;
                getContents(dstream, mapIndex, elementOfList); //mapDir[1].size()
            }        
        }
        //cout<<"Going past 1 index of of 2 paths in mapDir"<<endl;
    }
}

//Was used in Version 1 and worked fine
/*
void FileIndexer::getContents(DIR *dstream, int mapIndex, int elementOfList){
    struct dirent *fPtr;
    while((fPtr = readdir(dstream)) != NULL){            
        if(fPtr->d_type == DT_DIR){
            string dirName = fPtr->d_name;
            if(dirName != "." && dirName != ".."){                    
                mapDir[mapIndex+1].push_back(mapDir[mapIndex].at(elementOfList)+ dirName + "/");
                //cout << "Show : " << mapDir[mapIndex+1].back() << endl;
            }
        }
        if(fPtr->d_type != DT_DIR ){ //change here at 6th Oct 2025
            //cout << fPtr->d_name << " -> d_type: " << fPtr->d_type << endl;
            string fileName = fPtr->d_name;
            vectorFile.push_back(mapDir[mapIndex].at(elementOfList)+ fileName);
        }
    }
    closedir(dstream);
}
*/


 void FileIndexer::getContents(DIR *dstream, int mapIndex, int elementOfList){
    struct dirent *fPtr;
    while((fPtr = readdir(dstream)) != NULL){            
        std::string parentPath = mapDir[mapIndex].at(elementOfList);

        if(fPtr->d_type == DT_DIR){
            std::string dirName = fPtr->d_name;
            if(dirName != "." && dirName != ".."){                    
                std::string fullDirPath = parentPath + dirName + "/";
                mapDir[mapIndex+1].push_back(fullDirPath);

                // --- Metadata collection for directory ---
                DirMeta dmeta;
                dmeta.fullPath = fullDirPath;

                struct stat st;
                if(stat(fullDirPath.c_str(), &st) == 0){
                    dmeta.ctime = st.st_ctime; // inode change / fallback creation
                }

                int idx = dirsMeta.size();
                dirsMeta.push_back(dmeta);
                std::string key = dirName;
                std::transform(key.begin(), key.end(), key.begin(), ::tolower); // normalize
                dirNameIndex[key].push_back(idx);
                // --- End directory metadata ---
            }
        }

        if(fPtr->d_type != DT_DIR){
            std::string fileName = fPtr->d_name;
            std::string fullFilePath = parentPath + fileName;
            vectorFile.push_back(fullFilePath);

            // --- Metadata collection for file ---
            FileMeta fmeta;
            fmeta.fullPath = fullFilePath;

            struct stat st;
            if(stat(fullFilePath.c_str(), &st) == 0){
                fmeta.size = st.st_size;
                fmeta.mtime = st.st_mtime;
                fmeta.ctime = st.st_ctime;
            }

            filesMeta.push_back(fmeta);
            // --- End file metadata ---
        }
    }
    closedir(dstream);
}

void FileIndexer::mergeIndividualVectors(){

    for (int i = 0; i < mapDir.size(); ++i) {
        std::vector<std::string> &v = mapDir[i];  // get the vector at map index i    
        // Append all elements of v to MainVector
        TotalPathVector.insert(TotalPathVector.end(), v.begin(), v.end());
    }
    cout<<"Total Dir Path Vector Size: "<<TotalPathVector.size()<<endl;
}


void FileIndexer::clearTheMap(){
    mapDir.clear();
}


bool FileIndexer::lexicalComparatorFunction(const string &path1, const string &path2){
    std::string p1 = path1;
    std::string p2 = path2;

    // Remove trailing slashes if any
    if (!p1.empty() && p1.back() == '/') p1.pop_back();
    if (!p2.empty() && p2.back() == '/') p2.pop_back();

    // Extract last word
    size_t pos1 = p1.find_last_of('/');
    size_t pos2 = p2.find_last_of('/');
    std::string lastWord1 = (pos1 == std::string::npos) ? p1 : p1.substr(pos1 + 1);
    std::string lastWord2 = (pos2 == std::string::npos) ? p2 : p2.substr(pos2 + 1);
    
    if (lastWord1 != lastWord2) {
        return lastWord1 < lastWord2;  // true if path1 comes before path2
    } else {
        return path1 < path2;          // tie-breaker: compare full path
    }
}


void FileIndexer::sortThePathVector(){
    std::sort(TotalPathVector.begin(), TotalPathVector.end(), lexicalComparatorFunction);
}

bool FileIndexer::lexicalFileComparatorFunction(const string &path1, const string &path2){
    std::string p1 = path1;
    std::string p2 = path2;

    // Remove trailing slashes if any
    //if (!p1.empty() && p1.back() == '/') p1.pop_back();
    //if (!p2.empty() && p2.back() == '/') p2.pop_back();

    // Extract last word
    size_t pos1 = p1.find_last_of('/');
    size_t pos2 = p2.find_last_of('/');
    std::string lastWord1 = (pos1 == std::string::npos) ? p1 : p1.substr(pos1 + 1);
    std::string lastWord2 = (pos2 == std::string::npos) ? p2 : p2.substr(pos2 + 1);
    
    if (lastWord1 != lastWord2) {
        return lastWord1 < lastWord2;  // true if path1 comes before path2
    } else {
        return path1 < path2;          // tie-breaker: compare full path
    }
}

void FileIndexer::sortTheFilePathVector(){
    std::sort(vectorFile.begin(), vectorFile.end(), lexicalFileComparatorFunction);
}

void FileIndexer::createIndexMap(){

    for (int i = 0; i < TotalPathVector.size(); ++i) {

        string currentWord;
        string currentPath = TotalPathVector[i]; //currentPath was &currentPath
        
        if(!currentPath.empty() && currentPath.back()=='/') currentPath.pop_back();
        size_t pos = currentPath.find_last_of('/');
        if(pos != std::string::npos) currentWord = currentPath.substr(pos +1);

        
        //std::string &word = TotalPathVector[i];
        if (currentWord.empty()) continue; // skip empty strings if any

        char key;
        if (isdigit(currentWord[0])) {
            key = '0'; // group all digits under '0'
        } else {
            key = currentWord[0]; // use first character directly
        }

        // If first time seeing this key, set start index
        if (indexMap.find(key) == indexMap.end()) {
            indexMap[key].first = i;
        }

        // Always update end index
        indexMap[key].second = i;
    }

    // Print the results
    for (const auto &entry : indexMap) {
        std::cout << "Key: " << entry.first 
                  << " => Start: " << entry.second.first
                  << ", End: " << entry.second.second << "\n";
    }
}

void FileIndexer::createFileIndexMap(){

    for (int i = 0; i < vectorFile.size(); ++i) {

        string currentWord;
        string currentPath = vectorFile[i];
        
        //if(!currentPath.empty() && currentPath.back()=='/') currentPath.pop_back();
        if(!currentPath.empty()){
            size_t pos = currentPath.find_last_of('/');
            if(pos != std::string::npos) currentWord = currentPath.substr(pos +1);
        }

        
        //std::string &word = TotalPathVector[i];
        if (currentWord.empty()) continue; // skip empty strings if any

        char key;
        if (isdigit(currentWord[0])) {
            key = '0'; // group all digits under '0'
        } else {
            key = currentWord[0]; // use first character directly
        }

        // If first time seeing this key, set start index
        if (indexFileMap.find(key) == indexFileMap.end()) {
            indexFileMap[key].first = i;
        }

        // Always update end index
        indexFileMap[key].second = i;
    }

    // Print the results
    for (const auto &entry : indexFileMap) {
        std::cout << "Key: " << entry.first 
                  << " => Start: " << entry.second.first
                  << ", End: " << entry.second.second << "\n";
    }
}

void FileIndexer::displayAllFiles(){
    cout << "Showing all the file-names "<< endl;
    std::vector<string>::iterator it;
    for(it=vectorFile.begin(); it != vectorFile.end(); ++it){
        cout << *it << endl;
    }
    cout << "Total size of vector for file-names is " <<vectorFile.size() << endl;
}

void FileIndexer::displayTotalDirectories(){
    cout << "Showing all the directories "<< endl;
    std::vector<string>::iterator it;
    for(it=TotalPathVector.begin(); it != TotalPathVector.end(); ++it){
        cout << *it << endl;
    }
    cout << "Total size of Dir vector  is " << TotalPathVector.size() << endl;
}



void FileIndexer::interactiveSearchHybrid() {
    string query;

    auto toLowerStr = [](const string &s) -> string {
        string result;
        for (char c : s) result += tolower(c);
        return result;
    };

    auto splitFilenameWords = [](const string &filename) -> vector<string> {
        vector<string> words;
        string word;
        for (char c : filename) {
            if (c == ' ' || c == '_' || c == '-') {
                if (!word.empty()) {
                    words.push_back(word);
                    word.clear();
                }
            } else {
                word += c;
            }
        }
        if (!word.empty()) words.push_back(word);
        return words;
    };

    cout << "\nHybrid interactive search started. Type 'exit' to quit.\n";

    while (true) {
        cout << "\nEnter directory (with trailing slash) or filename to search: ";
        getline(cin >> ws, query);

        if (query.empty()) {
            cout << "Empty input. Try again.\n";
            continue;
        }
        if (query == "exit") break;

        bool queryIsDir = (!query.empty() && query.back() == '/');
        if (queryIsDir) query.pop_back();

        string queryLower = toLowerStr(query);
        bool found = false;

        if (queryIsDir) {
            // ---------- Directory search (unchanged) ----------
            for (const string &path : TotalPathVector) {
                if (path.back() != '/') continue; // skip files
                string pathCopy = path;
                if (!pathCopy.empty() && pathCopy.back() == '/') pathCopy.pop_back();
                stringstream ss(pathCopy);
                string component;
                while (getline(ss, component, '/')) {
                    if (toLowerStr(component) == queryLower) {
                        cout << path << '\n';
                        found = true;
                        break;
                    }
                }
            }
        } else {
            // ---------- File search (optimized with index lookup) ----------
            char key = isdigit(queryLower[0]) ? '0' : queryLower[0];
            auto it = indexFileMap.find(key);

            if (it == indexFileMap.end()) {
                cout << "No files starting with '" << key << "'.\n";
                continue;
            }

            int start = it->second.first;
            int end = it->second.second;

            for (int i = start; i <= end && i < (int)vectorFile.size(); ++i) {
                const string &path = vectorFile[i];
                size_t pos = path.find_last_of('/');
                string filename = (pos == string::npos) ? path : path.substr(pos + 1);

                string filenameLower = toLowerStr(filename);

                // ---------- Exact match first ----------
                if (filenameLower == queryLower) {
                    cout << path << '\n';
                    found = true;
                    continue;
                }

                // ---------- Partial keyword match (word-based) ----------
                vector<string> fileWords = splitFilenameWords(filenameLower);
                vector<string> queryWords = splitFilenameWords(queryLower);

                if (queryWords.size() > fileWords.size()) continue;

                bool sequenceMatch = false;
                for (size_t j = 0; j <= fileWords.size() - queryWords.size(); ++j) {
                    bool match = true;
                    for (size_t k = 0; k < queryWords.size(); ++k) {
                        if (fileWords[j + k] != queryWords[k]) {
                            match = false;
                            break;
                        }
                    }
                    if (match) {
                        sequenceMatch = true;
                        break;
                    }
                }

                if (sequenceMatch) {
                    cout << path << '\n';
                    found = true;
                }
            }
        }

        if (!found) cout << "No match found for '" << query << "'.\n";
    }

    cout << "Hybrid interactive search exited.\n";
}



void FileIndexer::printFilesMeta() {
    std::cout << "=== File Metadata (up to 10 entries) ===\n";
    int limit = std::min(10, (int)filesMeta.size());
    for (int i = 0; i < limit; ++i) {
        const FileMeta &f = filesMeta[i];
        std::cout << "Path: " << f.fullPath 
                  << ", Size: " << f.size 
                  << ", mtime: " << f.mtime 
                  << ", ctime: " << f.ctime 
                  << "\n";
    }
}

// Function to print DirMeta
void FileIndexer::printDirsMeta() {
    std::cout << "=== Directory Metadata (up to 10 entries) ===\n";
    int limit = std::min(10, (int)dirsMeta.size());
    for (int i = 0; i < limit; ++i) {
        const DirMeta &d = dirsMeta[i];
        std::cout << "Path: " << d.fullPath 
                  << ", ctime: " << d.ctime 
                  << "\n";
    }
}

// Function to print directory name index map
void FileIndexer::printDirNameIndex() {
    std::cout << "=== Directory Name Index (up to 10 entries) ===\n";
    int count = 0;
    for (const auto &entry : dirNameIndex) {
        if (count >= 10) break;
        std::cout << "Dir Name: " << entry.first << " => Indices: ";
        for (int idx : entry.second) {
            std::cout << idx << " ";
        }
        std::cout << "\n";
        ++count;
    }
}


int main(){
    FileIndexer object = FileIndexer();
    object.firstPass();
    object.getContentsCaller();
    object. mergeIndividualVectors();
    object.clearTheMap();
    object.sortThePathVector();
    //object.createIndexMap(); //dir indexing. was used but does not work for directories within
    //object.displayAllFiles(); //to see a very large data of file paths

    cout<<endl;
    //cout << "Index Range Map for Files "<< endl;

    object.sortTheFilePathVector();
    object.createFileIndexMap();

    //object.displayTotalDirectories();
    //object.displayAllFiles();
    

    //Printing of metadata - important. shows only 10 by the limit
    //object.printFilesMeta();
    //object.printDirsMeta();
    //object.printDirNameIndex();

    //search function - Important
    object.interactiveSearchHybrid();


    return 0; 
}