#pragma once
#include <cstddef>
#include <iterator>
#include <list>

// 使用中と待機中のオブジェクトを保持し、破棄せず再利用するプール。
// TはInitializeForPool()とResetForReuse()を実装する。
// list::spliceでノードを移すため、再利用時のノード確保とTのコピーは発生しない。
template<class T>
class ObjectPool
{
public:
    using Iterator = typename std::list<T>::iterator;

    // 初回に必要数を用意する。再初期化では既存のオブジェクトを再利用する。
    void Initialize(std::size_t initialCount)
    {
        ReleaseAll();
        if (GetCapacity() < initialCount)
        {
            AddSlots(initialCount - GetCapacity());
        }
    }

    // 未使用のオブジェクトを取得し、前回の使用データをリセットする。
    // 使用中リストの末尾へ追加するため、元の発射順を保持できる。
    T& Acquire()
    {
        if (available_.empty())
        {
            // 上限による発射漏れを避けるため、不足時だけまとめて拡張する。
            AddSlots(kGrowthCount);
        }
        active_.splice(active_.end(), available_, available_.begin());
        T& object = active_.back();
        object.ResetForReuse();
        return object;
    }

    // 使用中の1個を待機中へ戻し、更新を続けるための次の位置を返す。
    // 引数はこのプールの使用中リスト内の有効なイテレータに限る。
    Iterator Release(Iterator position)
    {
        Iterator next = std::next(position);
        available_.splice(available_.end(), active_, position);
        return next;
    }

    // 形態移行・撃破時などに、全オブジェクトを破棄せず待機中へ戻す。
    void ReleaseAll()
    {
        available_.splice(available_.end(), active_);
    }

    // 使用中の先頭を取得する。待機中のものは更新・描画しない。
    Iterator begin()
    {
        return active_.begin();
    }

    // 使用中リストの終端を取得する。
    Iterator end()
    {
        return active_.end();
    }

    // 確保済みの総数を取得する。使用中と待機中の合計。
    std::size_t GetCapacity() const
    {
        return active_.size() + available_.size();
    }

    // 現在使用中の数を取得する。
    std::size_t GetActiveCount() const
    {
        return active_.size();
    }

private:
    // 新しい枠を追加したときだけ、GPUリソースなどの初期化を行う。
    void AddSlots(std::size_t count)
    {
        for (std::size_t i = 0; i < count; ++i)
        {
            available_.emplace_back();
            available_.back().InitializeForPool();
        }
    }

    static constexpr std::size_t kGrowthCount = 32;
    std::list<T> active_;
    std::list<T> available_;
};
