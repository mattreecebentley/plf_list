#include "plf_tools.h"

#include <functional> // std::greater
#include <vector> // range-insert testing
#include <algorithm> // std::find
#include <cstdio> // log redirection
#include <cstdlib> // abort

#ifdef PLF_MOVE_SEMANTICS_SUPPORT
	#include <utility> // std::move
	#include <memory> // std::shared_ptr
#endif


#ifdef PLF_TYPE_TRAITS_SUPPORT
	#include <type_traits> // std::is_trivially_destructible, etc
#endif


#include "plf_list.h"




void title3(const char *message_text)
{
	printf("\n%s\n", message_text);
}


void title1(const char *title_text)
{
	printf("\n\n\n*** %s ***\n", title_text);
	printf("===========================================\n\n\n");
}


void title2(const char *title_text)
{
	printf("\n\n--- %s ---\n", title_text);
}



void failpass(const char *test_type, bool condition)
{
	printf("%s: ", test_type);

	if (condition)
	{
		printf("Pass\n");
	}
	else
	{
		printf("Fail\n");
		getchar();
		abort();
	}
}




struct small_struct
{
	double *empty_field_1;
	double unused_number;
	unsigned int empty_field2;
	double *empty_field_3;
	int number;
	unsigned int empty_field4;

	small_struct(const int num): number(num) {};
};





// For remove_if testing:

template <class T>
struct larger_than_fifteen
{
	bool operator() (const T &value)
	{
		return value> 15;
	}
};



#ifdef PLF_VARIADICS_SUPPORT
	struct perfect_forwarding_test
	{
		const bool success;

		perfect_forwarding_test(int&& /*perfect1*/, int& perfect2)
			: success(true)
		{
			perfect2 = 1;
		}

		template <typename T, typename U>
		perfect_forwarding_test(T&& /*imperfect1*/, U&& /*imperfect2*/)
			: success(false)
		{}
	};
#endif


unsigned int generic_global =  0;

struct small_struct_non_trivial
{
	double *empty_field_1;
	double unused_number;
	unsigned int empty_field2;
	double *empty_field_3;
	double number;
	unsigned int empty_field4;

	int operator * () const { return static_cast<int>(number); };
	bool operator == (const small_struct_non_trivial &source) const { return source.number == number; };
	bool operator != (const small_struct_non_trivial &source) const { return source.number != number; };
	bool operator> (const small_struct_non_trivial &source) const { return number> source.number; };
	bool operator <(const small_struct_non_trivial &source) const { return number <source.number; };
	bool operator>= (const small_struct_non_trivial &source) const { return number>= source.number; };
	bool operator <= (const small_struct_non_trivial &source) const { return number <= source.number; };

	small_struct_non_trivial(const unsigned int num): number(num) {};

	~small_struct_non_trivial()
	{
		++generic_global;
	}
};



#ifdef PLF_CPP20_SUPPORT
	struct weakly_ordered // Compares by key only, so equivalent values can differ
	{
		int key, extra;
		std::weak_ordering operator <=> (const weakly_ordered &source) const { return key <=> source.key; }
		bool operator == (const weakly_ordered &source) const { return key == source.key; }
	};
#endif



int main()
{
	freopen("errors.log","w", stderr);

	using namespace plf;

	#if defined(PLF_INITIALIZER_LIST_SUPPORT) || defined(PLF_MOVE_SEMANTICS_SUPPORT)
		bool passed = true;
	#endif

	#ifndef PLF_INITIALIZER_LIST_SUPPORT
		printf("Initializer_list support (C++11 or higher) is required for most tests. Most tests will skipped without it. Press ENTER to continue.\n");
		getchar();
	#endif


	title1("One-off tests (no random/fuzz components)");

	#if defined(PLF_MOVE_SEMANTICS_SUPPORT) && defined(PLF_VARIADICS_SUPPORT)
	{
		title2("Emplace, move and Reverse iterate tests");

		plf::list<small_struct> s_list1;


		for (int counter = 0; counter != 254; ++counter)
		{
			s_list1.emplace_back(counter);
		}

		small_struct temp = s_list1.emplace_back(254);

		failpass("Emplace_back return value test", temp.number == 254);


		int test_counter = 0;

		for (plf::list<small_struct>::iterator it = s_list1.begin(); it != s_list1.end(); ++it)
		{
			if (test_counter++ != it->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Emplace_back test", passed);


		for (plf::list<small_struct>::reverse_iterator rit = s_list1.rbegin(); rit != s_list1.rend(); ++rit)
		{
			if (--test_counter != rit->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Reverse iteration test", passed);


		for (int counter = -1; counter != -255; --counter)
		{
			s_list1.emplace_front(counter);
		}

		temp = s_list1.emplace_front(-255);

		failpass("Emplace_front return value test", temp.number == -255);


		test_counter = -255;

		for (plf::list<small_struct>::iterator it = s_list1.begin(); it != s_list1.end(); ++it)
		{
			if (test_counter++ != it->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Emplace_front test", passed);


		test_counter = 255;

		for (plf::list<small_struct>::reverse_iterator rit = s_list1.rbegin(); rit != s_list1.rend(); ++rit)
		{
			if (--test_counter != rit->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Reverse iteration test 2", passed);



		title2("Move tests");

		plf::list<small_struct> s_list2(std::move(s_list1));


		test_counter = 255;

		for (plf::list<small_struct>::reverse_iterator rit = s_list2.rbegin(); rit != s_list2.rend(); ++rit)
		{
			if (--test_counter != rit->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Move constructor", passed && s_list1.empty());

		s_list1.emplace_back(3);  // Reuse the moved list will cause segmentation fault

		failpass("Emplace post-moved-list test", s_list1.size() == 1);

		s_list1 = std::move(s_list2);

		test_counter = 255;

		for (plf::list<small_struct>::reverse_iterator rit = s_list1.rbegin(); rit != s_list1.rend(); ++rit)
		{
			if (--test_counter != rit->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Move assignment", passed && s_list2.empty());


		title2("Copy tests");



		s_list2 = s_list1;


		test_counter = 255;

		for (plf::list<small_struct>::reverse_iterator rit = s_list2.rbegin(); rit != s_list2.rend(); ++rit)
		{
			if (--test_counter != rit->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Copy assignment", passed);


		plf::list<small_struct> s_list3(s_list1);


		test_counter = 255;

		for (plf::list<small_struct>::reverse_iterator rit = s_list3.rbegin(); rit != s_list3.rend(); ++rit)
		{
			if (--test_counter != rit->number)
			{
				passed = false;
				break;
			}
		}

		failpass("Copy constructor", passed);

		title2("Shared_ptr tests");

		plf::list<std::shared_ptr<int>> shared_ptr_list;
		shared_ptr_list.reserve(20);

		failpass("Shared_ptr list reserve test", shared_ptr_list.capacity() == 20);

		// May crash here if shared_ptr_list destruction fails.
	}
	#endif


	{
		title2("Intra-list splice tests");

		plf::list<int> list1;


		for (int counter = 0; counter != 255; ++counter)
		{
			list1.push_back(counter);
		}


		int original_total = 0;

		for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
		{
			original_total += *it;
		}

		plf::list<int>::iterator it1 = list1.begin(), it2 = list1.begin(), it3 = list1.begin();

		std::advance(it1, 25);
		std::advance(it2, 5);

		list1.splice(it2, it1);

		it1 = list1.begin();
		std::advance(it1, 5);

		failpass("Single splice", *it1 == 25);


		it1 = list1.begin();
		std::advance(it1, 152);

		list1.splice(list1.begin(), it1);

		failpass("Single splice to begin", *(list1.begin()) == 152);

		list1.splice(list1.end(), it2);

		it1 = --(list1.end());

		failpass("Single splice to end", *it1 == 5);

		it2 = it1 = list1.begin();

		std::advance(it1, 50);
		std::advance(it2, 61);
		std::advance(it3, 70);

		list1.splice(it3, it1, it2);

		bool pass = true;

		it3 = list1.begin();
		std::advance(it3, 60);

		for (int test = 50; test != 60; ++test)
		{
			if (*it3 != test)
			{
				pass = false;
			}
			++it3;
		}

		failpass("Range splice", pass == true);


		it2 = it1 = list1.begin();

		std::advance(it1, 80);
		std::advance(it2, 121);


		list1.splice(list1.end(), it1, it2);

		pass = true;

		it3 = list1.end();
		std::advance(it3, -41);

		for (int test = 80; test != 120; ++test)
		{
			if (*it3 != test)
			{
				pass = false;
			}
			++it3;
		}

		failpass("Range splice to end", pass == true);



		it2 = it1 = list1.begin();

		std::advance(it1, 40);
		std::advance(it2, 46);

		list1.splice(list1.begin(), it1, it2);

		pass = true;

		it3 = list1.begin();

		for (int test = 40; test != 45; ++test)
		{
			if (*it3 != test)
			{
				pass = false;
			}
			++it3;
		}

		failpass("Range splice to begin", pass == true);

		int total = 0;
		for (it1 = list1.begin(); it1 != list1.end(); ++it1)
		{
			total += *it1;
		}

		failpass("Post-splicing data consistency", total == original_total);

		{ // Splices which should have no effect
			plf::list<int> list2;

			for (int counter = 1; counter != 5; ++counter)
			{
				list2.push_back(counter); // 1 2 3 4
			}

			plf::list<int>::iterator two = list2.begin(), four = list2.end();
			++two;
			--four;

			list2.splice(two, two); // position == location
			list2.splice(four, two, two); // empty range

			const int expected[] = {1, 2, 3, 4};
			bool unchanged = list2.size() == 4;
			unsigned int index = 0;

			for (plf::list<int>::iterator it = list2.begin(); it != list2.end() && index != 5; ++it, ++index)
			{
				if (index >= 4 || *it != expected[index]) unchanged = false;
			}

			failpass("Splice without effect test", unchanged && index == 4);
		}
	}

	{
		title2("Test Basics");

		list<int *> p_list;

		failpass("List empty", p_list.empty());

		int ten = 10;
		p_list.push_front(&ten);

		failpass("List not-empty", !p_list.empty());

		title2("Iterator tests");

		failpass("Begin() working", **p_list.begin() == 10);
		failpass("End() working", p_list.begin() != p_list.end());


		p_list.clear();

		failpass("Begin = End after clear", p_list.begin() == p_list.end());

		int twenty = 20;

		for (unsigned int temp = 0; temp != 200; ++temp)
		{
			p_list.push_back(&ten);
			p_list.push_back(&twenty);
		}

		int total = 0, numtotal = 0;

		for(list<int *>::iterator the_iterator = p_list.begin(); the_iterator != p_list.end(); ++the_iterator)
		{
			++total;
			numtotal += **the_iterator;
		}

		failpass("Iteration count test", total == 400);
		failpass("Iterator access test", numtotal == 6000);

		list<int *>::iterator plus_twenty = p_list.begin();
		std::advance(plus_twenty, 20);
		list<int *>::iterator plus_two_hundred = p_list.begin();
		std::advance(plus_two_hundred, 200);

		failpass("Iterator + distance test", std::distance(p_list.begin(), plus_twenty) == 20);
		failpass("Iterator + distance test 2", std::distance(p_list.begin(), plus_two_hundred) == 200);

		#ifdef PLF_INITIALIZER_LIST_SUPPORT
			list<int *>::iterator next_iterator = std::next(p_list.begin(), 5);
			list<int *>::const_iterator prev_iterator = std::prev(p_list.cend(), 300);
		#else
			list<int *>::iterator next_iterator = p_list.begin();
			list<int *>::const_iterator prev_iterator = p_list.cend();
			std::advance(next_iterator, 5);
			std::advance(prev_iterator, -300);
		#endif

		failpass("Iterator next test", std::distance(p_list.begin(), next_iterator) == 5);
		failpass("Const iterator prev test", std::distance(prev_iterator, p_list.cend()) == 300);

		#if defined(__cplusplus) && __cplusplus>= 201402L
			list<int *>::iterator prev_iterator2 = std::prev(p_list.end(), 300);
			failpass("Iterator/Const iterator equality operator test", prev_iterator == prev_iterator2);
		#endif


		list<int *> p_list2;
		p_list2 = p_list;
		list<int *> p_list3(p_list);
		list<int *> p_list4(p_list2, p_list2.get_allocator());

		list<int *>::iterator it1 = p_list.begin();
		list<int *>::const_iterator cit(it1);

		failpass("Copy test", p_list2.size() == 400);
		failpass("Copy construct test", p_list3.size() == 400);
		failpass("Allocator-extended copy construct test", p_list4.size() == 400);


		failpass("Equality operator test", p_list == p_list2);
		failpass("Equality operator test 2", p_list2 == p_list3);

		p_list2.push_back(&ten);

		failpass("Inequality operator test", p_list2 != p_list3);

		#ifdef PLF_CPP20_SUPPORT
			failpass("Spaceship operator test", (p_list2 <=> p_list3) != std::strong_ordering::equal);

			{ // The comparison category must be the element type's, so lists of partially and weakly ordered types can be compared:
				list<double> d_list1 = {1.0, 2.0}, d_list2 = {1.0, 3.0}, nan_list = {std::numeric_limits<double>::quiet_NaN()};
				static_assert(std::is_same_v<decltype(d_list1 <=> d_list2), std::partial_ordering>);
				failpass("Spaceship operator partial_ordering test", d_list1 < d_list2 && d_list2 > d_list1 && d_list1 <= d_list1 && (nan_list <=> nan_list) == std::partial_ordering::unordered);

				list<weakly_ordered> w_list1 = {{1, 0}, {2, 0}}, w_list2 = {{1, 5}, {2, 6}}, w_list3 = {{1, 0}, {3, 0}};
				static_assert(std::is_same_v<decltype(w_list1 <=> w_list2), std::weak_ordering>);
				failpass("Spaceship operator weak_ordering test", (w_list1 <=> w_list2) == std::weak_ordering::equivalent && w_list1 < w_list3);

				list<int> i_list1 = {1, 2}, i_list2 = {1, 3};
				static_assert(std::is_same_v<decltype(i_list1 <=> i_list2), std::strong_ordering>);
				failpass("Spaceship operator strong_ordering test", i_list1 < i_list2 && i_list2 >= i_list1);
			}
		#endif

		numtotal = 0;
		total = 0;

		for (list<int *>::reverse_iterator the_iterator = p_list.rbegin(); the_iterator != p_list.rend(); ++the_iterator)
		{
			++total;
			numtotal += **the_iterator;
		}


		failpass("Reverse iteration count test", total == 400);
		failpass("Reverse iterator access test", numtotal == 6000);

		list<int *>::reverse_iterator r_iterator = p_list.rbegin();
		std::advance(r_iterator, 50);

		failpass("Reverse iterator advance and distance test", std::distance(p_list.rbegin(), r_iterator) == 50);

		#ifdef PLF_INITIALIZER_LIST_SUPPORT
			list<int *>::reverse_iterator r_iterator2 = std::next(r_iterator, 2);
		#else
			list<int *>::reverse_iterator r_iterator2 = r_iterator;
			std::advance(r_iterator2, 2);
		#endif

		failpass("Reverse iterator next and distance test", std::distance(p_list.rbegin(), r_iterator2) == 52);

		numtotal = 0;
		total = 0;

		for(list<int *>::iterator the_iterator = p_list.begin(); the_iterator != p_list.end(); std::advance(the_iterator, 2))
		{
			++total;
			numtotal += **the_iterator;
		}

		failpass("Multiple iteration test", total == 200);
		failpass("Multiple iteration access test", numtotal == 2000);

		numtotal = 0;
		total = 0;

		for(list<int *>::const_iterator the_iterator = p_list.cbegin(); the_iterator != p_list.cend(); ++the_iterator)
		{
			++total;
			numtotal += **the_iterator;
		}

		failpass("Const_iterator test", total == 400);
		failpass("Const_iterator access test", numtotal == 6000);


		numtotal = 0;
		total = 0;

		for(list<int *>::const_reverse_iterator the_iterator = --list<int *>::const_reverse_iterator(p_list.crend()); the_iterator != list<int *>::const_reverse_iterator(p_list.crbegin()); --the_iterator)
		{
			++total;
			numtotal += **the_iterator;
		}

		failpass("Const_reverse_iterator -- test", total == 399);
		failpass("Const_reverse_iterator -- access test", numtotal == 5980);

		total = 0;

		for(list<int *>::iterator the_iterator = ++list<int *>::iterator(p_list.begin()); the_iterator != p_list.end(); ++the_iterator)
		{
			++total;
			the_iterator = p_list.erase(the_iterator);

			if (the_iterator == p_list.end())
			{
				break;
			}
		}

		failpass("Partial erase iteration test", total == 200);
		failpass("Post-erase size test", p_list.size() == 200);

		const unsigned int temp_capacity = static_cast<unsigned int>(p_list.capacity());
		p_list.shrink_to_fit();
		failpass("Shrink_to_fit test", p_list.capacity() <temp_capacity);
		failpass("Shrink_to_fit test 2", p_list.capacity() == 200);

		{
			plf::list<int> p_list_s;
			p_list_s.push_back(1);
			p_list_s.push_back(7);
			p_list_s.push_back(3);
			p_list_s.push_back(5);
			p_list_s.push_back(4);

			p_list_s.shrink_to_fit();
			failpass("Shrink_to_fit test 3", p_list_s.size() == 5);

			p_list_s.resize(4);
			failpass("Resize post-shrink-to-fit test", p_list_s.size() == 4);

			p_list_s.shrink_to_fit();
			failpass("Shrink_to_fit test 4", p_list_s.size() == 4);
		}

		total = 0;

		for(list<int *>::reverse_iterator the_iterator = p_list.rbegin(); the_iterator != p_list.rend();)
		{
			++the_iterator;
			list<int *>::iterator it = the_iterator.base(); // grabs the_iterator--, essentially
			p_list.erase(it);
			++total;
		}

		failpass("Full erase reverse iteration test", total == 200);
		failpass("Post-erase size test", p_list.size() == 0);

		for (unsigned int temp = 0; temp != 200; ++temp)
		{
			p_list.push_back(&ten);
			p_list.push_back(&twenty);
		}

		total = 0;

		for(list<int *>::iterator the_iterator = --list<int *>::iterator(p_list.end()); the_iterator != p_list.begin(); --the_iterator)
		{
			++total;
		}

		failpass("Negative iteration test", total == 399);


		total = 0;

		for(list<int *>::iterator the_iterator = --(list<int *>::iterator(p_list.end())); the_iterator != p_list.begin() && the_iterator != ++plf::list<int *>::iterator(p_list.begin()); std::advance(the_iterator, -2))
		{
			++total;
		}

		failpass("Negative multiple iteration test", total == 199);

		#ifdef PLF_MOVE_SEMANTICS_SUPPORT
			p_list2 = std::move(p_list);
			failpass("Move test", p_list2.size() == 400);

			list<int *> p_list5(p_list2);
			list<int *> p_list6(std::move(p_list5), p_list2.get_allocator());

			failpass("Allocator-extended move construct test", p_list6.size() == 400);
		#else
			p_list2 = p_list;
		#endif

		p_list3 = p_list2;

		failpass("Copy test 2", p_list3.size() == 400);

		p_list2.push_back(&ten);

		p_list2.swap(p_list3);

		failpass("Swap test", p_list2.size() == p_list3.size() - 1);

		swap(p_list2, p_list3);

		failpass("Swap test 2", p_list3.size() == p_list2.size() - 1);

		failpass("max_size() test", p_list2.max_size()> p_list2.size());

	}



	{
		title2("Different insertion-style tests");

		#ifdef PLF_INITIALIZER_LIST_SUPPORT
			list<int> i_list = {1, 2, 3};

			failpass("Initializer-list constructor test", i_list.size() == 3);
		#else
			list<int> i_list(3, 1);
		#endif

		list<int> i_list2(i_list.begin(), i_list.end());

		failpass("Range-based constructor test", i_list2.size() == 3);

		list<int> i_list3(5000, 2);

		failpass("Fill construction test", i_list3.size() == 5000);

		i_list2.insert(i_list2.end(), 500000, 5);

		failpass("Fill insertion test", i_list2.size() == 500003);

		std::vector<int> some_ints(500, 2);

		i_list2.insert(i_list2.begin(), some_ints.begin(), some_ints.end());

		failpass("Fill insertion test", i_list2.size() == 500503);

		#ifdef PLF_INITIALIZER_LIST_SUPPORT
			i_list = {5, 4, 3, 2, 1};

			failpass("Initializer-list operator = test", i_list.size() == 5 && i_list.front() == 5);
		#endif

	}


	#ifdef PLF_VARIADICS_SUPPORT
	{
		title2("Perfect Forwarding tests");

		list<perfect_forwarding_test> pf_list;

		int lvalue = 0;
		int &lvalueref = lvalue;

		pf_list.emplace(pf_list.end(), 7, lvalueref);

		failpass("Perfect forwarding test", (*pf_list.begin()).success);
		failpass("Perfect forwarding test 2", lvalueref == 1);
	}


	{
		title2("Basic emplace_back test");

		list<small_struct> ss_list;
		int total1 = 0, total2 = 0;

		for (int counter = 0; counter != 100; ++counter)
		{
			ss_list.emplace_back(counter);
			total1 += counter;
		}

		for (list<small_struct>::iterator it = ss_list.begin(); it != ss_list.end(); ++it)
		{
			total2 += it->number;
		}

		failpass("Basic emplace test", total1 == total2);
		failpass("Basic emplace test 2", ss_list.size() == 100);
	}
	#endif


	{
		title2("Shrink_to_fit when empty test");

		list<int> bug;
		bug.shrink_to_fit(); // Shouldn't crash here
	}


	{
		title2("Trim_capacity when empty test");

		list<int> bug;
		bug.trim_capacity(); // Shouldn't crash here
		failpass("Trim_capacity when empty test", bug.capacity() == 0);

		#ifdef PLF_MOVE_SEMANTICS_SUPPORT
		{
			list<int> moved_from;
			moved_from.push_back(1);
			list<int> moved_to(std::move(moved_from));
			moved_from.trim_capacity(); // A moved-from list has no blocks either
			failpass("Trim_capacity when moved from test", moved_from.capacity() == 0 && moved_to.size() == 1);
		}
		#endif
	}


	{
		title2("Erase from front capacity test");

		list<int> erased;

		for (int temp = 0; temp != 1000; ++temp)
		{
			erased.push_back(temp);
		}

		while (!erased.empty())
		{
			erased.erase(erased.begin()); // Emptied blocks are moved to the back of the block vector, not freed
		}

		const list<int>::size_type temp_capacity = erased.capacity();

		for (list<int>::size_type temp = 0; temp != temp_capacity; ++temp)
		{
			erased.push_back(1);
		}

		failpass("Erase from front capacity test", erased.capacity() == temp_capacity);
	}


	#ifdef PLF_TYPE_TRAITS_SUPPORT
	{
		title2("Trivially copyable iterators tests");

		{
			typedef plf::list<small_struct_non_trivial> list_type;
			failpass("Non-trivial iterators", std::is_trivially_copyable<list_type::iterator>::value);
			failpass("Non-trivial const_iterators", std::is_trivially_copyable<list_type::const_iterator>::value);

			failpass("Non-trivial reverse_iterators", std::is_trivially_copyable<list_type::reverse_iterator>::value);
			failpass("Non-trivial reverse_const_iterators", std::is_trivially_copyable<list_type::const_reverse_iterator>::value);
		}

		{
			typedef plf::list<int> list_type;
			failpass("Trivial iterators", std::is_trivially_copyable<list_type::iterator>::value);
			failpass("Trivial const_iterators", std::is_trivially_copyable<list_type::const_iterator>::value);

			failpass("Trivial reverse_iterators", std::is_trivially_copyable<list_type::reverse_iterator>::value);
			failpass("Trivial reverse_const_iterators", std::is_trivially_copyable<list_type::const_reverse_iterator>::value);
		}
	}
	#endif

	title3("Non-Looped tests passed, press Enter");

	getchar();


	title1("Looped tests (random/fuzz components)");

	for (unsigned int prime_loop_counter = 0; prime_loop_counter != 50; ++prime_loop_counter)
	{
		int test_counter = 1;

		{
			title2("Non-trivial type tests");
			plf::list<small_struct_non_trivial> sslist1;

			for (int counter = 0; counter != 50; ++counter)
			{
				sslist1.push_back(small_struct_non_trivial(counter));
			}

			unsigned int size = static_cast<unsigned int>(sslist1.size());
			failpass("Non-trivial insert test", size == 50);

			for (plf::list<small_struct_non_trivial>::iterator it = sslist1.begin(); it != sslist1.end();)
			{
				if ((rand() & 7) == 0)
				{
					it = sslist1.erase(it);
					--size;
				}
				else
				{
					++it;
				}
			}

			failpass("Non-trivial erase test", sslist1.size() == size);
		}


		#ifdef PLF_INITIALIZER_LIST_SUPPORT
		{
			title2("Merge tests");
			plf::list<int> list1;

			list1.insert(list1.end(), {1, 3, 5, 7, 9});
			plf::list<int> list2 = {2, 4, 6, 8, 10};

			list1.merge(list2);

			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u, ", *it);

				if (test_counter++ != *it)
				{
					passed = false;
				}
			}

			failpass("Merge test", passed);

			{ // The lists do not alternate, so this checks that merge() compares elements (example from cppreference)
				plf::list<int> list3 = {5, 9, 1, 3, 3};
				plf::list<int> list4 = {8, 7, 2, 3, 4, 4};
				list3.sort();
				list4.sort();
				list3.merge(list4);

				const int expected[] = {1, 2, 3, 3, 3, 4, 4, 5, 7, 8, 9};
				bool merge_passed = list3.size() == 11 && list4.empty();
				unsigned int index = 0;

				for (plf::list<int>::iterator it = list3.begin(); it != list3.end() && index != 11; ++it, ++index)
				{
					if (*it != expected[index]) merge_passed = false;
				}

				failpass("Merge unevenly distributed lists test", merge_passed && index == 11);
			}



			title2("Clear tests");

			list1.clear();
			list2.clear();

			list1.push_back(15);

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				++test_counter;
			}

			failpass("Push_back singular post-clear test", list1.size() == static_cast<unsigned int>(test_counter) && list1.size() == 1);


			list1.insert(list1.begin(), 14);

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				++test_counter;
			}

			failpass("Insert singular post-clear test", list1.size() == static_cast<unsigned int>(test_counter) && list1.size() == 2);


			list1.clear();



			title2("Splice tests");

			list1 = {1, 2, 3, 4, 5};
			list2 = {6, 7, 8, 9, 10};


			list1.splice(list1.end(), list2);

			test_counter = 1;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,  ", *it);

				if (test_counter++ != *it)
				{
					passed = false;
				}
			}

			failpass("Test splice at end", passed);


			list1.clear();
			list2.clear();



			list1 = {1, 2, 3, 4, 5};
			list2 = {6, 7, 8, 9, 10};


			list1.splice(list1.begin(), list2);


			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);
				test_counter += *it;
			}

			failpass("Test splice at begin", test_counter == 55);



			list1.clear();
			list2.clear();

			list1 = {1, 2, 3, 4, 5};
			list2 = {6, 7, 8, 9, 10};

			plf::list<int>::iterator it2 = list1.begin();
			std::advance(it2, 3);

			list1.splice(it2, list2);

			test_counter = 0;

			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);
				test_counter += *it;
			}

			list1.clear();
			list2.clear();


			for (int counter = 1; counter != 25; ++counter)
			{
				list1.push_back(counter);
				list2.push_back(counter + 25);
			}


			plf::list<int>::iterator it3 = list1.begin();
			std::advance(it3, 18);

			list1.splice(it3, list2);

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);
				test_counter += *it;
			}

			failpass("Test splice past middle", test_counter == 1200);


			list1.clear();
			list2.clear();

			for (int counter = 5; counter != 36; ++counter)
			{
				list1.push_back(counter);
				list2.push_front(counter);
			}


			list1.splice(list1.begin(), list2);

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);
				test_counter += *it;
			}

			failpass("Large list splice", test_counter == 1240);



			title2("Sort tests");

			list1.sort();

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if(*it <test_counter)
				{
					passed = false;
				}

				test_counter = *it;
			}

			failpass("Sort ((default) less than)", passed);


			list1.sort(std::greater<int>());

			test_counter = 65535;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if(*it> test_counter)
				{
					passed = false;
				}

				test_counter = *it;
			}

			failpass("Sort ((predicate), greater than)", passed);



			title2("Reverse tests");

			list1.reverse();

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if(*it <test_counter)
				{
					passed = false;
				}

				test_counter = *it;
			}

			failpass("Reverse test 1", passed);

			list2.clear();
			plf::list<int> list3;

			int counter2 = 50000;
			for (int counter = 0; counter != 50000; ++counter)
			{
				list2.push_back(counter);
				list3.push_back(--counter2);
			}

			list2.reverse();

			it2 = list2.begin(), it3 = list3.begin();

			do
			{
				if (*it2++ != *it3++)
				{
					passed = false;
					break;
				}
			} while(it2 != list2.end());

			failpass("Reverse test 2", passed);

			plf::list<int>::reverse_iterator rend_iterator = list2.rend();
			--rend_iterator; // The first element

			failpass("Reverse rend() test", *rend_iterator == list2.front());


			title2("Unique tests");

			list1.unique();

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if(*it == test_counter)
				{
					passed = false;
				}

				test_counter = *it;
			}

			failpass("Unique test", passed);




			title2("Remove tests");

			list1.remove_if(larger_than_fifteen<int>());

			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if (*it> 15)
				{
					passed = false;
				}
			}

			failpass("remove_if (> 15) test", passed);


			list1.clear();
			list2.clear();



			list1 = {5, 5, 4, 4};

			list1.remove(5);


			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if(*it == 5)
				{
					passed = false;
				}
			}

			failpass("remove ( == 5) test", passed);


			list1.remove(4);
			failpass("Remove to create empty list test", list1.empty());


			title2("Reserve tests");

			list1.clear();
			list2.clear();


			list1.reserve(4097);

			printf("\nInitial capacity after reserve = %u\n", static_cast<unsigned int>(list1.capacity()));

			failpass("Reserve from empty test", list1.capacity()>= 4097);



			list1.push_back(15);

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				++test_counter;
			}

			failpass("Push_back singular test post-reserve", list1.size() == static_cast<unsigned int>(test_counter));




			list1.insert(list1.end(), 10000, 15);

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				++test_counter;
			}

			printf("\nSize (after iteration) = %u\n", test_counter);
			printf("\nCapacity after insertion = %u\n", static_cast<unsigned int>(list1.capacity()));

			failpass("Fill-insert test", list1.size() == 10001 && test_counter == 10001 && list1.capacity()>= 10001);



			list1.reserve(15000);
			printf("\nCapacity after 2nd reserve = %u\n", static_cast<unsigned int>(list1.capacity()));
			failpass("Reserve post-insertion test", list1.capacity()>= 15000);



			title2("Resize tests");

			list1.resize(2);
			printf("\nCapacity after resize = %u\n", static_cast<unsigned int>(list1.capacity()));

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);
				++test_counter;
			}

			failpass("Resize test", list1.size() == 2 && test_counter == 2);



			title2("Assign tests");

			std::vector<int> test_vector = {1, 2, 3, 4, 5, 6, 7, 8, 9, 10};

			list1.assign(test_vector.begin(), test_vector.end());
			printf("\nCapacity after range-assign = %u\n", static_cast<unsigned int>(list1.capacity()));

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if (++test_counter != *it)
				{
					passed = false;
				}
			}

			failpass("Range-assign test", list1.size() == 10 && test_counter == 10 && passed);



			list1.assign(20, 1);
			printf("\nCapacity after fill-assign = %u\n", static_cast<unsigned int>(list1.capacity()));

			test_counter = 0;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);
				++test_counter;

				if (*it != 1)
				{
					passed = false;
				}
			}

			failpass("Fill-assign test", list1.size() == 20 && test_counter == 20 && passed);




			std::initializer_list<int> inlist = {10, 9, 8, 7, 6, 5, 4, 3, 2, 1};


			list1.assign(inlist);
			printf("\nCapacity after initializer-list assign = %u\n", static_cast<unsigned int>(list1.capacity()));

			test_counter = 11;
			for (plf::list<int>::iterator it = list1.begin(); it != list1.end(); ++it)
			{
				printf("%u,   ", *it);

				if (--test_counter != *it)
				{
					passed = false;
				}
			}

			failpass("Initializer-list assign test", list1.size() == 10 && test_counter == 1 && passed);


			#ifdef PLF_MOVE_SEMANTICS_SUPPORT
			{
				plf::list<int> move_list;
				move_list.push_back(1);
				move_list.push_back(2);

				std::vector<int> move_source(3, 9);

				move_list.assign(std::make_move_iterator(move_source.begin()), std::make_move_iterator(move_source.end())); // replaces 1 2

				failpass("Move-iterator assign test", move_list.size() == 3 && move_list.front() == 9 && move_list.back() == 9);

				move_list.insert(move_list.end(), std::make_move_iterator(move_source.begin()), std::make_move_iterator(move_source.begin() + 2));

				failpass("Move-iterator insert test", move_list.size() == 5);
			}
			#endif


			title2("Insert tests");


			list2.insert(list2.end(), test_vector.begin(), test_vector.end());

			test_counter = 1;

			for (plf::list<int>::iterator it = list2.begin(); it != list2.end(); ++it)
			{
				printf("%u,   ", *it);

				if (test_counter++ != *it)
				{
					passed = false;
				}
			}

			failpass("Range-insert test", passed);

			#ifdef PLF_CPP20_SUPPORT
	 		{
				plf::list<int> list5(list2.begin(), list2.cend());

				failpass("Range construction with differing iterators test", list5.size() == list2.size());

				plf::list<int> list6;
				list6.insert(list6.end(), list2.begin(), list2.cend());

	 			failpass("Range insertion with differing iterators test", list6.size() == list2.size());
	 		}
			#endif


			list2.insert(list2.begin(), 50, 50000);


			test_counter = 0;

			for (plf::list<int>::iterator it = list2.begin(); it != list2.end(); ++it)
			{
				++test_counter;
			}

			failpass("Fill-insert post range-insert test", test_counter == 60 && list2.size() == 60);



			test_counter = 0;

			while (!list2.empty())
			{
				for (plf::list<int>::iterator it = list2.begin(); it != list2.end();)
				{
					if ((rand() & 15) == 0)
					{
						list2.insert(it, 13);
					}

					if ((rand() & 7) == 0)
					{
						it = list2.erase(it);
					}
					else
					{
						++it;
					}

					++test_counter;
				}


				unsigned int size_counter = 0;

				for (plf::list<int>::iterator it = list2.begin(); it != list2.end(); ++it)
				{
					++size_counter;
				}

				if (size_counter != list2.size())
				{
					printf("Failing at counter == %u\n", test_counter);
					getchar();
					abort();
				}
			}

			failpass("Erase and insert randomly till empty test", list2.empty());


			list1.clear();
			list2.clear();


			#ifdef PLF_VARIADICS_SUPPORT
				test_counter = 0;

				for (unsigned int counter = 0; counter != 500; ++counter)
				{
					list1.emplace_back(1);
					list2.emplace_front(1);
					test_counter += 2;

					for (counter2 = 0; counter2 != 50; ++counter2)
					{
						if ((rand() & 7) == 0)
						{
							list1.emplace_back(counter2);
							++test_counter;
						}

						if ((rand() & 15) == 0)
						{
							list2.emplace_back(counter2);
							++test_counter;
						}
					}

					for (plf::list<int>::iterator it = list1.begin(); it != list1.end();)
					{
						if ((rand() & 7) == 0)
						{
							list1.insert(it, 13);
							++test_counter;
						}

						if ((rand() & 3) == 0)
						{
							it = list1.erase(it);
							--test_counter;
						}
						else
						{
							++it;
						}
					}


					for (plf::list<int>::iterator it = --list2.end(); it != list2.begin();)
					{
						if ((rand() & 7) == 0)
						{
							list2.insert(it, 13);
							++test_counter;
						}

						if ((rand() & 7) == 0)
						{
							it = list2.erase(it);
							--test_counter;
						}

						--it;
					}


					list2.splice(++list2.begin(), list1);
					test_counter -= static_cast<int>(list2.remove(1));

					unsigned int size_counter = 0;

					for (plf::list<int>::iterator it = list2.begin(); it != list2.end(); ++it)
					{
						++size_counter;
					}

					if (size_counter != list2.size())
					{
						printf("Failing at counter == %u\n", counter);
						getchar();
						abort();
					}
				}

				failpass("Erase and insert randomly + splicing test", test_counter == static_cast<int>(list2.size()));
			#endif
		}
		#endif



		{
			title2("Insert and Erase tests");

			list<int> i_list;

			for (int temp = 0; temp != 500000; ++temp)
			{
				i_list.push_back(temp);
			}


			failpass("Size after insert test", i_list.size() == 500000);


			list<int>::iterator found_item = std::find(i_list.begin(), i_list.end(), 5000);

			failpass("std::find iterator test", *found_item == 5000);


			list<int>::reverse_iterator found_item2 = std::find(i_list.rbegin(), i_list.rend(), 5000);

			failpass("std::find reverse_iterator test", *found_item2 == 5000);


			for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end(); ++the_iterator)
			{
				the_iterator = i_list.erase(the_iterator);
			}

			failpass("Erase alternating test", i_list.size() == 250000);

			do
			{
				for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end();)
				{
					if ((rand() & 7) == 0)
					{
						the_iterator = i_list.erase(the_iterator);
					}
					else
					{
						++the_iterator;
					}
				}

			} while (!i_list.empty());

			failpass("Erase randomly till-empty test", i_list.size() == 0);


			i_list.clear();

			for (unsigned int temp = 0; temp != 30000; ++temp)
			{
				i_list.push_back(1);
			}

			failpass("Size after reinitialize + insert test", i_list.size() == 30000);

			unsigned short count2 = 0;

			do
			{
				for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end();)
				{
					if ((rand() & 7) == 0)
					{
						the_iterator = i_list.erase(the_iterator);
						++count2;
					}
					else
					{
						++the_iterator;
					}
				}

			} while (count2 <15000);

			failpass("Erase randomly till half-empty test", i_list.size() == 30000u - count2);

			for (unsigned int temp = 0; temp != count2; ++temp)
			{
				i_list.push_front(1);
			}

			failpass("Size after reinsert test", i_list.size() == 30000);




			unsigned int sum = 0;

			for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end();)
			{
				if (++sum == 3)
				{
					sum = 0;
					the_iterator = i_list.erase(the_iterator);
				}
				else
				{
					i_list.insert(the_iterator, 1);
					++the_iterator;
				}
			}

			failpass("Alternating insert/erase test", i_list.size() == 40000);


			do
			{
				for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end();)
				{
					if ((rand() & 3) == 0)
					{
						++the_iterator;
						i_list.push_front(1);
					}
					else
					{
						the_iterator = i_list.erase(the_iterator);
					}
				}
			} while (!i_list.empty());

			failpass("Random insert/erase till empty test", i_list.size() == 0);


			for (unsigned int temp = 0; temp != 500000; ++temp)
			{
				i_list.push_back(10);
			}

			failpass("Insert post-erase test", i_list.size() == 500000);
			list<int>::iterator it2 = i_list.begin();
			std::advance(it2, 250000);


			for (; it2 != i_list.end();)
			{
				it2 = i_list.erase(it2);
			}

			failpass("Large multi-increment iterator test", i_list.size() == 250000);


			for (unsigned int temp = 0; temp != 250000; ++temp)
			{
				i_list.push_back(10);
			}

			list<int>::iterator end_iterator = i_list.end();
			std::advance(end_iterator, -250000);

			for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != end_iterator;)
			{
				the_iterator = i_list.erase(the_iterator);
			}

			failpass("Large multi-decrement iterator test", i_list.size() == 250000);


			for (unsigned int temp = 0; temp != 250000; ++temp)
			{
				i_list.push_front(10);
			}


			int total = 0;

			for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end(); ++the_iterator)
			{
				total += *the_iterator;
			}

			failpass("Re-insert post-heavy-erasure test", total == 5000000);


			end_iterator = i_list.end();
			std::advance(end_iterator, -50001);
			list<int>::iterator begin_iterator = i_list.begin();
			std::advance(begin_iterator, 300000);

			for (list<int>::iterator the_iterator = begin_iterator; the_iterator != end_iterator;)
			{
				the_iterator = i_list.erase(the_iterator);
			}

			failpass("Non-end decrement + erase test", i_list.size() == 350001);


			for (unsigned int temp = 0; temp != 100000; ++temp)
			{
				i_list.push_back(10);
			}

			begin_iterator = i_list.begin();
			std::advance(begin_iterator, 300001);


			for (list<int>::iterator the_iterator = begin_iterator; the_iterator != i_list.end();)
			{
				the_iterator = i_list.erase(the_iterator);
			}

			failpass("Non-beginning increment + erase test", i_list.size() == 300001);

			list<int>::iterator temp_iterator = i_list.begin();
			std::advance(temp_iterator, 2); // Advance test 1

			i_list.erase(temp_iterator);
			temp_iterator = i_list.begin(); // Check edge-case with advance when erasures present in initial group
			std::advance(temp_iterator, 500);

			for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end();)
			{
				the_iterator = i_list.erase(the_iterator);
			}

			failpass("Total erase test", i_list.empty());


			i_list.clear();
			i_list.shrink_to_fit();

			const unsigned int temp_capacity2 = static_cast<unsigned int>(i_list.capacity());
			i_list.reserve(1000);
			failpass("List reserve test", temp_capacity2 != i_list.capacity());
			failpass("List reserve test2", i_list.capacity() == 1000);

			unsigned int count = 0;

			for (unsigned int loop1 = 0; loop1 != 50000; ++loop1)
			{
				for (unsigned int loop = 0; loop != 10; ++loop)
				{
					if ((rand() & 7) == 0)
					{
						i_list.push_back(1);
						++count;
					}
				}

				for (list<int>::iterator the_iterator = i_list.begin(); the_iterator != i_list.end();)
				{
					if ((rand() & 7) == 0)
					{
						the_iterator = i_list.erase(the_iterator);
						--count;
					}
					else
					{
						++the_iterator;
					}
				}
			}

			failpass("Multiple sequential small insert/erase commands test", count == i_list.size());
		}



		{
			title2("unordered_find tests");

			list<int> i_list;

			for (int temp = 0; temp != 1000; ++temp)
			{
				i_list.push_back(10);
				i_list.push_back(20);
			}

			i_list.push_back(50);

			list<int>::iterator found_item = i_list.unordered_find_single(10);

			failpass("unordered_find_single test 1", *found_item == 10);


			found_item = i_list.unordered_find_single(20);

			failpass("unordered_find_single test 2", *found_item == 20);


			found_item = i_list.unordered_find_single(50);

			failpass("unordered_find_single test 3", --(list<int>::iterator(i_list.end())) == found_item);


			#if defined(__cplusplus) && __cplusplus>= 201103L
				found_item = i_list.unordered_find_single([](const int x){return x> 20;});
				failpass("unordered_find_single test 4", *found_item == 50);
			#endif


			list<list<int>::iterator> found_items_list = i_list.unordered_find_multiple(20, 50);

			failpass("unordered_find_multiple test", found_items_list.size() == 50);


			found_items_list = i_list.unordered_find_multiple(10, 135);

			failpass("unordered_find_multiple test 2", found_items_list.size() == 135);


			#if defined(__cplusplus) && __cplusplus>= 201103L
				found_items_list = i_list.unordered_find_multiple([](const int x){return x> 10;}, 2000);
				failpass("unordered_find_multiple test 3", found_items_list.size() == 1001);
			#endif


			found_items_list = i_list.unordered_find_all(10);

			failpass("unordered_find_all test", found_items_list.size() == 1000);


			found_items_list = i_list.unordered_find_all(20);

			failpass("unordered_find_all test 2", found_items_list.size() == 1000);


			found_items_list = i_list.unordered_find_all(50);

			failpass("unordered_find_all test 3", found_items_list.size() == 1);


			#if defined(__cplusplus) && __cplusplus>= 201103L
				found_items_list = i_list.unordered_find_all([](const int x){return x> 10;});
				failpass("unordered_find_all test 4", found_items_list.size() == 1001);
			#endif
		}



		{
			title2("Range-erase tests");

			list<int> i_list;

			for (int counter = 0; counter != 1000; ++counter)
			{
				i_list.push_back(counter);
			}


			list<int>::iterator it1 = i_list.begin(), it2 = i_list.begin(), it3;

			std::advance(it1, 500);
			std::advance(it2, 800);

			it3 = i_list.erase(it1, it2);

			int counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Simple range-erase test 1", counter == 700 && i_list.size() == 700);

			failpass("Range-erase return value test", it3 == it2);


			it1 = it2 = i_list.begin();

			std::advance(it1, 400);
			std::advance(it2, 500); // This should put it2 past the point of previous erasures

			i_list.erase(it1, it2);

			counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Simple range-erase test 2", counter == 600 && i_list.size() == 600);



			it2 = it1 = i_list.begin();

			std::advance(it1, 4);
			std::advance(it2, 9); // This should put it2 past the point of previous erasures

			i_list.erase(it1, it2);

			counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Simple range-erase test 3", counter == 595 && i_list.size() == 595);




			it2 = it1 = i_list.begin();

			std::advance(it2, 50);

			i_list.erase(it1, it2);

			counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Range-erase from begin() test 1", counter == 545 && i_list.size() == 545);




			it1 = i_list.begin();
			it2 = i_list.end();

			std::advance(it1, 345); // Test erasing and validity when it removes the final group in list
			i_list.erase(it1, it2);

			counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Range-erase to end() test 1", counter == 345 && i_list.size() == 345);



			i_list.clear();

			for (counter = 0; counter != 3000; ++counter)
			{
				i_list.push_back(counter);
			}

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				it = i_list.erase(it);

				if (it == i_list.end())
				{
					break;
				}
			}

			it2 = it1 = i_list.begin();

			std::advance(it1, 4);
			std::advance(it2, 600);
			i_list.erase(it1, it2);

			counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Range-erase with list already half-erased, alternating erasures", counter == 904 && i_list.size() == 904);



			i_list.clear();

			for (counter = 0; counter != 3000; ++counter)
			{
				i_list.push_back(counter);
			}

			test_counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				if ((rand() & 1) == 0)
				{
					it = i_list.erase(it);
					++test_counter;
				}
			}

			failpass("Random erasures vs size check", test_counter == static_cast<int>(3000 - i_list.size()));

			if (i_list.size() <500)
			{
				i_list.resize(800, 1);
			}

			it1 = i_list.begin();
			it2 = i_list.end();

			std::advance(it1, 400);
			i_list.erase(it1, it2);

			counter = 0;

			for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
			{
				++counter;
			}

			failpass("Range-erase with list already third-erased, randomizes erasures", counter == 400 && i_list.size() == 400);



			unsigned int size, range1, range2, internal_loop_counter;

			for (unsigned int loop_counter = 0; loop_counter != 50; ++loop_counter)
			{
				i_list.clear();

				for (counter = 0; counter != 1000; ++counter)
				{
					i_list.push_back(counter);
				}

				internal_loop_counter = 0;

				while (!i_list.empty())
				{
					it2 = it1 = i_list.begin();

					size = static_cast<unsigned int>(i_list.size());
					range1 = static_cast<unsigned int>(rand()) % size;
					range2 = range1 + 1 + (static_cast<unsigned int>(rand()) % (size - range1));
					std::advance(it1, range1);
					std::advance(it2, range2);

					i_list.erase(it1, it2);

					counter = 0;

					for (list<int>::iterator it = i_list.begin(); it != i_list.end(); ++it)
					{
						++counter;
					}

					if (i_list.size() != static_cast<unsigned int>(counter))
					{
						printf("Fail. loop counter: %u, internal_loop_counter: %u\n", loop_counter, internal_loop_counter);
						getchar();
						abort();
					}

					if (i_list.size()> 2)
					{ // Test to make sure our stored erased_locations are valid
						i_list.push_back(1);
						i_list.push_back(10);
					}

					++internal_loop_counter;
				}
			}

			failpass("Fuzz-test range-erase randomly until empty", i_list.size() == 0);
		}


		{
			title2("Sort tests");

			list<int> i_list;

			i_list.reserve(50000);

			for (unsigned int temp = 0; temp != 50000; ++temp)
			{
				i_list.push_back(rand() & 65535);
			}

			i_list.sort();

			bool sorted = true;
			int previous = 0;

			for (list<int>::iterator current = i_list.begin(); current != i_list.end(); ++current)
			{
				if (previous> *current)
				{
					sorted = false;
					break;
				}

				previous = *current;
			}

			failpass("Less-than sort test", sorted);

			i_list.sort(std::greater<int>());

			previous = 65536;

			for (list<int>::iterator current = i_list.begin(); current != i_list.end(); ++current)
			{
				if (previous <*current)
				{
					sorted = false;
					break;
				}

				previous = *current;
			}

			failpass("Greater-than sort test", sorted);
		}

	}


	title1("All tests passed! Press Enter to Exit.");
	getchar();

	return 0;
}
