#pragma once
#include <vector>
#include <iostream>
#include <robin_hood.h>
#include <unordered_set>
#include <numeric>
#include "defs.hpp"
#include "timer.hpp"

typedef u16 tok_t;

struct pair_t {
	tok_t a,b;
	bool operator==(const pair_t& k) const {
		return (a==k.a)&&(b==k.b);
	}
};

namespace robin_hood {
	template<>
	struct hash<pair_t> {
		size_t operator()(const pair_t& v) const noexcept {
			return (static_cast<size_t>(v.a) << (sizeof(tok_t) * 8) | v.b);
		}
	};
}



template <class Key,class Value>
robin_hood::pair<Key,Value> maxValuePair(robin_hood::unordered_map<Key,Value> const& x)
{
	return (*std::max_element(x.begin(),x.end(),[](const robin_hood::pair<Key,Value>& p1,const robin_hood::pair<Key,Value>& p2) { return p1.second < p2.second; } ));
};

std::string tokDecode(tok_t symbol,std::vector<pair_t>& dict) {
	std::string out;
	tok_t a = dict[symbol].a,b = dict[symbol].b;
	//unpair_tok(dict[symbol],a,b);
	if(a < 128) {
		char c[2] = {static_cast<char>(a),'\0'};
		out.append(c);
	}
	else {
		out.append(tokDecode(a,dict));
	}
	if(b < 128) {
		char c[2] = {static_cast<char>(b),'\0'};
		out.append(c);
	}
	else {
		out.append(tokDecode(b,dict));
	}
	return out;
};

class BPE {
private:
	std::vector<pair_t> dict;
public:
	std::unordered_set<std::string> strdict;
	BPE(std::string text) {
		dict.reserve(32768);
		for(tok_t i = 0; i<128; i++) {
			dict.emplace_back(pair_t{i,0});
		}

		std::vector<tok_t> c_text(text.size());
		for(i32 i = 0; i < text.size(); i++) {
			if(text[i] < 0) continue;
			c_text[i] = static_cast<tok_t>(text[i]);
		}
		preprocess(c_text);
	}
	void refine(std::vector<tok_t> text) {
		for(i32 i = 0; i < text.size(); i++) {
			strdict.insert(tokDecode(text[i],dict));
		}
		cout << "dictionary size: " << strdict.size() << endl;
	}
	void preprocess(std::vector<tok_t> text) {
		robin_hood::unordered_map<pair_t,u32> count; // pair , count
		
		std::vector<tok_t> new_text; new_text.reserve(text.size());

		timer t_perf(true);
		float sum_elp_t = 0;
		
		// pairing 

		for(i32 iter=1;;iter++) {
			
			for(i32 i = 0; i < text.size() - 1; i++) {
				//pair_t tok = pair_tok(text[i],text[i + 1]);
				pair_t tok{text[i],text[i + 1]};

				if(count.find(tok) == count.end()) {
					count[tok] = 1;
				}
				else {
					count[tok]++;
				}
			}

			auto  tokKVPair = (*std::max_element(count.begin(),count.end(),[](const robin_hood::pair<pair_t,u32>& p1,const robin_hood::pair<pair_t,u32>& p2) { return p1.second < p2.second; })); // returns the key with the max value

			pair_t tok_pair = tokKVPair.first;
			
			if(tokKVPair.second < 2 || dict.size() >= 16384) break;

			//tok_t tok_a,tok_b;
			//unpair_tok(tok_pair,tok_a,tok_b);

			//if(tok_a < 128 && tok_b < 128) cout << char(tok_a) << char(tok_b) << endl;

			tok_t tok_index = dict.size();
			dict.push_back(tok_pair);

			new_text.resize(0);
			u32 copy_count = 0, copy_start = 0;

			for(i32 i = 0; i < text.size() - 1; i++) {
				//pair_t tok = pair_tok(text[i],text[i + 1]);
				pair_t tok{text[i],text[i+1]};

				if(tok == tok_pair) {

					if(copy_count > 0) {
						new_text.resize(new_text.size() + copy_count);

						copy(text.begin() + copy_start,text.begin()+i,new_text.end()-copy_count);
					}

					new_text.push_back(tok_index);
					if(new_text.back() >= dict.size()) abort();
					i++;
					copy_start = i+1;
					copy_count = 0;
				}
				else {
					copy_count++;
				}
			}

			if(copy_count > 0) {
				new_text.resize(new_text.size() + copy_count + 1);
				copy(text.begin() + copy_start,text.end(),new_text.end() - copy_count - 1); // copy remaining
			}

			text = new_text;
			
			count.clear();


			if(iter % 128 == 0 && iter != 0) {
				float elp_t = t_perf.end();

				sum_elp_t += elp_t;

				std::cout << "encoded text.size()=" << text.size() << " dict.size()=" << dict.size() << " elapsed " << elp_t << "s" << " avg " << sum_elp_t / (iter / 128) << "s" << std::endl;

				t_perf.start();
			}
			
		}
		
		refine(text);
	}
};