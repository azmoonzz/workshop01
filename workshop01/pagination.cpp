#include "pagination.h"

PageInfo Paginator::calculatePageInfo(int totalRecords, int currentPage, int pageSize) {
    PageInfo info;
    info.totalRecords = totalRecords;
    info.totalPages = (totalRecords + pageSize - 1) / pageSize;
    info.currentPage = min(max(1, currentPage), info.totalPages);
    info.hasNext = info.currentPage < info.totalPages;
    info.hasPrev = info.currentPage > 1;
    return info;
}

void Paginator::displayPageNavigation(const PageInfo& info) {
    cout << "\n--- Page " << info.currentPage << " of " << info.totalPages;
    cout << " (" << info.totalRecords << " total records) ---\n";

    if (info.hasPrev || info.hasNext) {
        cout << "Navigation: ";
        if (info.hasPrev) cout << "Previous ";
        if (info.hasNext) cout << "Next ";
        cout << "Back to menu\n";
    }
}