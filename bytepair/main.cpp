#include <iostream>
#include "defs.hpp"
#include "bpe.hpp"

using namespace std;

int main() {
	FILE* file = nullptr;
	fopen_s(&file,"C:\\Users\\pietr\\Desktop\\datasets\\language\\cc-main-2025-26-000-00000.txt","rb");
	
	vector<char> buffer(4096i64 * 512);
	
	if(file != nullptr) {
		fread(buffer.data(),1,buffer.size(),file);
		buffer.back() = '\0';
	}
	else {
		abort();
	}
	
	const string text(buffer.begin(),buffer.end());
	
	BPE bpe(text);
	
	FILE* tokens;
	fopen_s(&tokens,"tokens.txt","w");
	if(!tokens) abort();
	
	for(auto str : bpe.strdict) {
		str.append("\n");
		for(auto c : str) {
			//if(c < 30 || c>=127) abort();
		}
		fwrite(str.data(),sizeof(char),str.size(),tokens);
	}
}