#pragma once

template <typename T>
class DynamicArray
{
public:
    DynamicArray() : data_(nullptr), size_(0), capacity_(0) {}

    DynamicArray(int count, const T& value=T()) : data_(nullptr), size_(0), capacity_(0)
    {
        if(count>0)
        {
            reserve(count);
            for(int i=0;i<count;i++)
            {
                data_[i]=value;
            }
            size_=count;
        }
    }

    DynamicArray(const DynamicArray& other) : data_(nullptr), size_(0), capacity_(0)
    {
        if(other.size_>0)
        {
            data_=new T[other.size_];
            capacity_=other.size_;
            size_=other.size_;
            for(int i=0;i<size_;i++)
            {
                data_[i]=other.data_[i];
            }
        }
    }

    DynamicArray& operator=(const DynamicArray& other)
    {
        if(this==&other)
        {
            return *this;
        }
        T* next=nullptr;
        if(other.size_>0)
        {
            next=new T[other.size_];
            for(int i=0;i<other.size_;i++)
            {
                next[i]=other.data_[i];
            }
        }
        delete[] data_;
        data_=next;
        size_=other.size_;
        capacity_=other.size_;
        return *this;
    }

    ~DynamicArray()
    {
        delete[] data_;
    }

    int size() const
    {
        return size_;
    }

    int capacity() const
    {
        return capacity_;
    }

    bool empty() const
    {
        return size_==0;
    }

    void reserve(int newCapacity)
    {
        if(newCapacity<=capacity_)
        {
            return;
        }
        T* next=new T[newCapacity];
        for(int i=0;i<size_;i++)
        {
            next[i]=data_[i];
        }
        delete[] data_;
        data_=next;
        capacity_=newCapacity;
    }

    void resize(int newSize, const T& value=T())
    {
        if(newSize<0)
        {
            newSize=0;
        }
        if(newSize>capacity_)
        {
            reserve(newSize);
        }
        for(int i=size_;i<newSize;i++)
        {
            data_[i]=value;
        }
        size_=newSize;
    }

    void push_back(const T& value)
    {
        if(size_>=capacity_)
        {
            int nextCap=capacity_==0 ? 4 : capacity_*2;
            reserve(nextCap);
        }
        data_[size_]=value;
        size_++;
    }

    void pop_back()
    {
        if(size_>0)
        {
            size_--;
        }
    }

    void clear()
    {
        size_=0;
    }

    void eraseAt(int index)
    {
        if(index<0 || index>=size_)
        {
            return;
        }
        for(int i=index;i<size_-1;i++)
        {
            data_[i]=data_[i+1];
        }
        size_--;
    }

    void insertAt(int index, const T& value)
    {
        if(index<0)
        {
            index=0;
        }
        if(index>size_)
        {
            index=size_;
        }
        if(size_>=capacity_)
        {
            int nextCap=capacity_==0 ? 4 : capacity_*2;
            reserve(nextCap);
        }
        for(int i=size_;i>index;i--)
        {
            data_[i]=data_[i-1];
        }
        data_[index]=value;
        size_++;
    }

    T& operator[](int index)
    {
        return data_[index];
    }

    const T& operator[](int index) const
    {
        return data_[index];
    }

    T& front()
    {
        return data_[0];
    }

    const T& front() const
    {
        return data_[0];
    }

    T& back()
    {
        return data_[size_-1];
    }

    const T& back() const
    {
        return data_[size_-1];
    }

    T* begin()
    {
        return data_;
    }

    const T* begin() const
    {
        return data_;
    }

    T* end()
    {
        return data_+size_;
    }

    const T* end() const
    {
        return data_+size_;
    }

    int findIndex(const T& value) const
    {
        for(int i=0;i<size_;i++)
        {
            if(data_[i]==value)
            {
                return i;
            }
        }
        return -1;
    }

    bool contains(const T& value) const
    {
        return findIndex(value)!=-1;
    }

private:
    T* data_;
    int size_;
    int capacity_;
};
