#ifndef PAGINATION_H
#define PAGINATION_H

#include "cirms.h"

class Paginator {
public:
    static const int DEFAULT_PAGE_SIZE = 10;

    struct PageInfo {
        int currentPage;
        int totalPages;
        int totalRecords;
        bool hasNext;
        bool hasPrev;
    };

    static PageInfo calculatePageInfo(int totalRecords, int currentPage, int pageSize = DEFAULT_PAGE_SIZE);
    static void displayPageNavigation(const PageInfo& info);
};

using PageInfo = Paginator::PageInfo;

#endif