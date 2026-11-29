#ifndef PROGRAM_PAGER_H
#define PROGRAM_PAGER_H

#include <algorithm>
#include <utility>
#include <vector>

/**
 * Pages a list of entries over a fixed number of button slots.
 *
 * The screens of the game have a fixed number of buttons (for example five
 * crewed programs); a scenario may have more programs than that.  The pager
 * maps the visible slots to the entries of the current page and tells the
 * screen whether it has to offer paging at all (only if the list is longer
 * than the slots, so classic scenario screens look as before).
 */
class ProgramPager
{
public:
    ProgramPager(std::vector<int> entries, int slots)
        : entries_(std::move(entries)), slots_(std::max(1, slots)), page_(0)
    {
    }

    /** Whether more entries exist than the slots can show. */
    bool Needed() const
    {
        return int(entries_.size()) > slots_;
    }

    int PageCount() const
    {
        return std::max<int>(1, (int(entries_.size()) + slots_ - 1) / slots_);
    }

    int Page() const
    {
        return page_;
    }

    /** The entry shown in a slot of the current page, -1 if the slot is empty. */
    int At(int slot) const
    {
        const size_t i = size_t(page_) * slots_ + slot;
        return (slot >= 0 && slot < slots_ && i < entries_.size())
               ? entries_[i] : -1;
    }

    /** Go to the next (step > 0) or previous page, wrapping around. */
    void Turn(int step)
    {
        const int n = PageCount();
        page_ = ((page_ + (step < 0 ? -1 : 1)) % n + n) % n;
    }

    /** Show the page that contains an entry (no change if it is not listed). */
    void ShowEntry(int entry)
    {
        for (size_t i = 0; i < entries_.size(); i++) {
            if (entries_[i] == entry) {
                page_ = int(i) / slots_;
            }
        }
    }

private:
    std::vector<int> entries_;
    int slots_;
    int page_;
};

#endif // PROGRAM_PAGER_H
