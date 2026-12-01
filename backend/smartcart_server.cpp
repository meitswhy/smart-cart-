#include <iostream>
#include <string>
#include <vector>
#include <queue>
#include <stack>
#include <sstream>
#include <fstream>
#include <algorithm>
#include <iomanip>
#include <mutex>
#include <thread>
#include <memory>
#include <cstdlib>
#include <cstring>
#ifdef _WIN32
  #ifndef NOMINMAX
    #define NOMINMAX
  #endif
  #include <winsock2.h>
  #include <ws2tcpip.h>
  #pragma comment(lib, "ws2_32.lib")
  using socket_t = SOCKET;
  #define CLOSESOCK closesocket
#else
  #include <sys/types.h>
  #include <sys/socket.h>
  #include <netinet/in.h>
  #include <arpa/inet.h>
  #include <unistd.h>
  using socket_t = int;
  #define INVALID_SOCKET (-1)
  #define SOCKET_ERROR (-1)
  #define CLOSESOCK close
#endif
using namespace std;

// -------------------- PRODUCT --------------------
class Product {
private:
    int id;
    string name;
    double price;

public:
    Product() : id(0), name(""), price(0) {}
    Product(int i, string n, double p) : id(i), name(n), price(p) {}

    int getId() const { return id; }
    string getName() const { return name; }
    double getPrice() const { return price; }

    void display() const {
        cout << left << setw(8) << id << setw(18) << name
             << "Rs. " << fixed << setprecision(2) << price << '\n';
    }
};

// -------------------- AVL TREE: PRODUCT ID INDEX --------------------
// An AVL tree is a Binary Search Tree that automatically stays balanced.
class AVLTree {
private:
    struct Node {
        Product product;
        Node* left;
        Node* right;
        int height;

        Node(const Product& p) : product(p), left(nullptr), right(nullptr), height(1) {}
    };

    Node* root = nullptr;

    int height(Node* n) const { return n ? n->height : 0; }

    int balanceFactor(Node* n) const {
        return n ? height(n->left) - height(n->right) : 0;
    }

    void updateHeight(Node* n) {
        n->height = 1 + max(height(n->left), height(n->right));
    }

    Node* rightRotate(Node* y) {
        Node* x = y->left;
        Node* t2 = x->right;
        x->right = y;
        y->left = t2;
        updateHeight(y);
        updateHeight(x);
        return x;
    }

    Node* leftRotate(Node* x) {
        Node* y = x->right;
        Node* t2 = y->left;
        y->left = x;
        x->right = t2;
        updateHeight(x);
        updateHeight(y);
        return y;
    }

    Node* insertNode(Node* node, const Product& p) {
        if (!node) return new Node(p);

        if (p.getId() < node->product.getId())
            node->left = insertNode(node->left, p);
        else if (p.getId() > node->product.getId())
            node->right = insertNode(node->right, p);
        else
            return node; // duplicate product ID is not allowed

        updateHeight(node);
        int bf = balanceFactor(node);

        // LL case
        if (bf > 1 && p.getId() < node->left->product.getId())
            return rightRotate(node);
        // RR case
        if (bf < -1 && p.getId() > node->right->product.getId())
            return leftRotate(node);
        // LR case
        if (bf > 1 && p.getId() > node->left->product.getId()) {
            node->left = leftRotate(node->left);
            return rightRotate(node);
        }
        // RL case
        if (bf < -1 && p.getId() < node->right->product.getId()) {
            node->right = rightRotate(node->right);
            return leftRotate(node);
        }
        return node;
    }

    Node* searchNode(Node* node, int id) const {
        if (!node || node->product.getId() == id) return node;
        if (id < node->product.getId()) return searchNode(node->left, id);
        return searchNode(node->right, id);
    }

    void inorderNode(Node* node) const {
        if (!node) return;
        inorderNode(node->left);
        node->product.display();
        inorderNode(node->right);
    }

    Node* minValueNode(Node* node) const {
        Node* current = node;
        while (current && current->left) current = current->left;
        return current;
    }

    Node* deleteNode(Node* node, int id) {
        if (!node) return node;
        if (id < node->product.getId())
            node->left = deleteNode(node->left, id);
        else if (id > node->product.getId())
            node->right = deleteNode(node->right, id);
        else {
            if (!node->left || !node->right) {
                Node* temp = node->left ? node->left : node->right;
                if (!temp) {
                    delete node;
                    return nullptr;
                } else {
                    *node = *temp;
                    delete temp;
                }
            } else {
                Node* temp = minValueNode(node->right);
                node->product = temp->product;
                node->right = deleteNode(node->right, temp->product.getId());
            }
        }
        updateHeight(node);
        int bf = balanceFactor(node);
        if (bf > 1 && balanceFactor(node->left) >= 0) return rightRotate(node);
        if (bf > 1 && balanceFactor(node->left) < 0) {
            node->left = leftRotate(node->left);
            return rightRotate(node);
        }
        if (bf < -1 && balanceFactor(node->right) <= 0) return leftRotate(node);
        if (bf < -1 && balanceFactor(node->right) > 0) {
            node->right = rightRotate(node->right);
            return leftRotate(node);
        }
        return node;
    }

    void destroy(Node* node) {
        if (!node) return;
        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    ~AVLTree() { destroy(root); }

    void insert(const Product& p) { root = insertNode(root, p); }
    void remove(int id) { root = deleteNode(root, id); }

    bool search(int id, Product& result) const {
        Node* found = searchNode(root, id);
        if (!found) return false;
        result = found->product;
        return true;
    }

    void displaySortedById() const {
        cout << "\nProducts indexed by AVL Tree (inorder = ID ascending)\n";
        cout << left << setw(8) << "ID" << setw(18) << "Name" << "Price\n";
        inorderNode(root);
    }
};

// -------------------- LINKED LIST: CATALOGUE STORAGE --------------------
class ProductCatalogue {
private:
    struct ListNode {
        Product data;
        ListNode* next;
        ListNode(const Product& p) : data(p), next(nullptr) {}
    };

    ListNode* head = nullptr;
    AVLTree idIndex;

public:
    ~ProductCatalogue() {
        while (head) {
            ListNode* temp = head;
            head = head->next;
            delete temp;
        }
    }

    void addProduct(const Product& p) {
        // Keep the linked-list catalogue and AVL ID index in sync.
        Product existing;
        if (idIndex.search(p.getId(), existing)) {
            cout << "Product ID already exists.\n";
            return;
        }

        ListNode* node = new ListNode(p);
        if (!head) head = node;
        else {
            ListNode* current = head;
            while (current->next) current = current->next;
            current->next = node;
        }
        idIndex.insert(p);
        cout << "Product added successfully.\n";
    }

    void displayAll() const {
        cout << "\nProduct Catalogue\n";
        cout << left << setw(8) << "ID" << setw(18) << "Name" << "Price\n";
        for (ListNode* cur = head; cur; cur = cur->next) cur->data.display();
    }

    bool findById(int id, Product& result) const {
        return idIndex.search(id, result);
    }

    bool removeProduct(int id, Product& removed) {
        ListNode* prev = nullptr;
        ListNode* cur = head;
        while (cur) {
            if (cur->data.getId() == id) {
                removed = cur->data;
                if (prev) prev->next = cur->next;
                else head = cur->next;
                delete cur;
                idIndex.remove(id);
                return true;
            }
            prev = cur;
            cur = cur->next;
        }
        return false;
    }

    vector<Product> getProducts() const {
        vector<Product> products;
        for (ListNode* cur = head; cur; cur = cur->next)
            products.push_back(cur->data);
        return products;
    }

    void showAVLIndex() const { idIndex.displaySortedById(); }
};

// -------------------- MERGE SORT: PRICE SORTING --------------------
void merge(vector<Product>& a, int left, int mid, int right) {
    vector<Product> temp;
    int i = left, j = mid + 1;
    while (i <= mid && j <= right) {
        if (a[i].getPrice() <= a[j].getPrice()) temp.push_back(a[i++]);
        else temp.push_back(a[j++]);
    }
    while (i <= mid) temp.push_back(a[i++]);
    while (j <= right) temp.push_back(a[j++]);
    for (int k = 0; k < (int)temp.size(); ++k) a[left + k] = temp[k];
}

void mergeSort(vector<Product>& a, int left, int right) {
    if (left >= right) return;
    int mid = left + (right - left) / 2;
    mergeSort(a, left, mid);
    mergeSort(a, mid + 1, right);
    merge(a, left, mid, right);
}

// -------------------- BINARY SEARCH: SORTED ARRAY DEMO --------------------
bool binarySearchById(const vector<Product>& sorted, int id, Product& result) {
    int low = 0, high = (int)sorted.size() - 1;
    while (low <= high) {
        int mid = low + (high - low) / 2;
        if (sorted[mid].getId() == id) {
            result = sorted[mid];
            return true;
        }
        if (sorted[mid].getId() < id) low = mid + 1;
        else high = mid - 1;
    }
    return false;
}



struct CartLine { Product product; int quantity; };
struct ApiOrder { int id; double amount; string status; };

string jsonEscape(const string& s);

// -------------------- OOP INHERITANCE: USER -> BUYER / SELLER --------------------
class User {
protected:
    int id;
    string name;
    string email;

public:
    User(int i, string n, string e) : id(i), name(std::move(n)), email(std::move(e)) {}
    virtual ~User() = default;

    int getId() const { return id; }
    string getName() const { return name; }
    string getEmail() const { return email; }

    virtual string getRole() const = 0;
    virtual string getDetail() const = 0;
    virtual double applyRoleDiscount(double subtotal) const { (void)subtotal; return 0.0; }
    virtual bool canShop() const { return true; }
    virtual bool canManageInventory() const { return false; }
    virtual bool canProcessOrders() const { return false; }

    string toJson() const {
        ostringstream o;
        o << "{\"id\":" << id
          << ",\"name\":\"" << jsonEscape(name) << "\""
          << ",\"email\":\"" << jsonEscape(email) << "\""
          << ",\"role\":\"" << jsonEscape(getRole()) << "\""
          << ",\"detail\":\"" << jsonEscape(getDetail()) << "\""
          << ",\"permissions\":{"
          << "\"canShop\":" << (canShop() ? "true" : "false") << ","
          << "\"canManageInventory\":" << (canManageInventory() ? "true" : "false") << ","
          << "\"canProcessOrders\":" << (canProcessOrders() ? "true" : "false")
          << "}}";
        return o.str();
    }
};

class Buyer : public User {
private:
    string tier;

public:
    Buyer(int i, string n, string e, string t = "Standard")
        : User(i, std::move(n), std::move(e)), tier(std::move(t)) {}

    string getRole() const override { return "buyer"; }
    string getDetail() const override { return tier; }
    double applyRoleDiscount(double subtotal) const override {
        return subtotal >= 5000.0 ? subtotal * 0.05 : 0.0;
    }
};

class Seller : public User {
private:
    string storeName;

public:
    Seller(int i, string n, string e, string store = "SmartCart Partner Store")
        : User(i, std::move(n), std::move(e)), storeName(std::move(store)) {}

    string getRole() const override { return "seller"; }
    string getDetail() const override { return storeName; }
    bool canShop() const override { return false; }
    bool canManageInventory() const override { return true; }
    bool canProcessOrders() const override { return true; }
};

static ProductCatalogue catalogue;
static vector<Product> removedProducts;
static vector<CartLine> cart;
static stack<Product> recentStack;
static queue<ApiOrder> orderQueue;
static int nextOrderId = 1001;
static int nextUserId = 2;
static unique_ptr<User> currentUser = make_unique<Buyer>(1, "Guest Buyer", "guest@smartcart.local", "Standard");
static mutex dataMutex;

string jsonEscape(const string& s) {
    string out;
    for (char c : s) {
        if (c == '"' || c == '\\') { out += '\\'; out += c; }
        else if (c == '\n') out += "\\n";
        else if (c == '\r') out += "\\r";
        else if (c == '\t') out += "\\t";
        else out += c;
    }
    return out;
}
string productJson(const Product& p) {
    ostringstream o;
    o << "{\"id\":" << p.getId() << ",\"name\":\"" << jsonEscape(p.getName())
      << "\",\"price\":" << p.getPrice() << "}";
    return o.str();
}
string productsJson(const vector<Product>& ps) {
    string out = "[";
    for (size_t i=0;i<ps.size();++i) { if(i) out += ","; out += productJson(ps[i]); }
    return out + "]";
}
string getParam(const string& target, const string& key) {
    size_t q=target.find('?'); if(q==string::npos) return "";
    string query=target.substr(q+1), token=key+"=";
    stringstream ss(query); string part;
    while(getline(ss,part,'&')) if(part.rfind(token,0)==0) return part.substr(token.size());
    return "";
}
int intField(const string& body,const string& key,int fallback=0) {
    string token="\""+key+"\""; size_t p=body.find(token);
    if(p==string::npos) return fallback;
    p=body.find(':',p); if(p==string::npos) return fallback; ++p;
    while(p<body.size() && (body[p]==' '||body[p]=='\"')) ++p;
    try { return stoi(body.substr(p)); } catch(...) { return fallback; }
}
double doubleField(const string& body,const string& key,double fallback=0.0) {
    string token="\""+key+"\""; size_t p=body.find(token);
    if(p==string::npos) return fallback;
    p=body.find(':',p); if(p==string::npos) return fallback; ++p;
    while(p<body.size() && (body[p]==' '||body[p]=='\"')) ++p;
    try { return stod(body.substr(p)); } catch(...) { return fallback; }
}
string stringField(const string& body,const string& key,const string& fallback="") {
    string token="\""+key+"\""; size_t p=body.find(token);
    if(p==string::npos) return fallback;
    p=body.find(':',p); if(p==string::npos) return fallback; ++p;
    while(p<body.size() && body[p]==' ') ++p;
    if(p>=body.size() || body[p]!='\"') return fallback;
    ++p; string out;
    while(p<body.size() && body[p]!='\"') {
        if(body[p]=='\\' && p+1<body.size()) { ++p; }
        out += body[p++];
    }
    return out;
}
string cartJson() {
    ostringstream o; double subtotal=0; int count=0;
    o << "{\"items\":[";
    for(size_t i=0;i<cart.size();++i) {
        if(i) o << ",";
        const auto& x=cart[i]; subtotal += x.product.getPrice()*x.quantity; count += x.quantity;
        o << "{\"product\":" << productJson(x.product) << ",\"quantity\":" << x.quantity << "}";
    }
    double discount=currentUser ? currentUser->applyRoleDiscount(subtotal) : 0.0;
    o << "],\"count\":"<<count<<",\"subtotal\":"<<subtotal<<",\"discount\":"<<discount
      <<",\"total\":"<<(subtotal-discount)<<"}";
    return o.str();
}
string ordersJson() {
    queue<ApiOrder> copy=orderQueue; string out="[";
    bool first=true;
    while(!copy.empty()) { auto x=copy.front();copy.pop();if(!first)out+=",";first=false;
      ostringstream o;o<<"{\"id\":"<<x.id<<",\"amount\":"<<x.amount<<",\"status\":\""<<x.status<<"\"}";out+=o.str();}
    return out+"]";
}
string recentJson() {
    stack<Product> copy=recentStack; string out="["; bool first=true;
    while(!copy.empty()){if(!first)out+=",";first=false;out+=productJson(copy.top());copy.pop();}
    return out+"]";
}
string response(const string& body,const string& type="application/json; charset=utf-8",int code=200,const string& label="OK") {
    ostringstream o; o<<"HTTP/1.1 "<<code<<" "<<label<<"\r\nContent-Type: "<<type
      <<"\r\nContent-Length: "<<body.size()<<"\r\nAccess-Control-Allow-Origin: *"
      <<"\r\nAccess-Control-Allow-Methods: GET, POST, OPTIONS"
      <<"\r\nAccess-Control-Allow-Headers: Content-Type"
      <<"\r\nConnection: close\r\nCache-Control: no-store\r\n\r\n"<<body;
    return o.str();
}
string handleRequest(const string& request) {
    istringstream in(request); string method,target,version; in>>method>>target>>version;
    if(method=="OPTIONS") return response("");
    if(method=="GET" && target=="/api/health")
        return response("{\"ok\":true,\"service\":\"SmartCart C++ DSA API\",\"port\":8765}");
    lock_guard<mutex> lock(dataMutex);
    if(method=="GET" && target=="/api/products/removed") {
        if(!currentUser || !currentUser->canManageInventory())
            return response("{\"error\":\"Seller account required to view removed catalogue.\"}","application/json; charset=utf-8",403,"Forbidden");
        return response(productsJson(removedProducts));
    }
    if(method=="GET" && target.rfind("/api/products",0)==0) {
        auto list=catalogue.getProducts();
        if(getParam(target,"sort")=="price") mergeSort(list,0,(int)list.size()-1);
        return response(productsJson(list));
    }
    if(method=="GET" && target.rfind("/api/search",0)==0) {
        int id=atoi(getParam(target,"id").c_str()); Product found;
        if(catalogue.findById(id,found)) return response("{\"found\":true,\"product\":"+productJson(found)+"}");
        return response("{\"found\":false,\"product\":null}");
    }
    if(method=="GET" && target=="/api/cart") return response(cartJson());
    if(method=="GET" && target=="/api/recent") return response(recentJson());
    if(method=="GET" && target=="/api/orders") return response(ordersJson());
    if(method=="GET" && target=="/api/auth/session") {
        return response("{\"loggedIn\":true,\"user\":"+currentUser->toJson()+"}");
    }
    size_t bodyPos=request.find("\r\n\r\n");
    string body=bodyPos==string::npos?"":request.substr(bodyPos+4);
    if(method=="POST" && target=="/api/auth/login") {
        string role=stringField(body,"role","buyer");
        string name=stringField(body,"name");
        string email=stringField(body,"email");
        string detail=stringField(body,"detail");
        if(role=="seller") {
            if(name.empty()) name="NovaTech Seller";
            if(email.empty()) email="seller@smartcart.local";
            if(detail.empty()) detail="NovaTech Store";
            currentUser=make_unique<Seller>(nextUserId++,name,email,detail);
        } else {
            if(name.empty()) name="Alex Buyer";
            if(email.empty()) email="buyer@smartcart.local";
            if(detail.empty()) detail="Prime Member";
            currentUser=make_unique<Buyer>(nextUserId++,name,email,detail);
        }
        return response("{\"loggedIn\":true,\"user\":"+currentUser->toJson()+"}");
    }
    if(method=="POST" && target=="/api/auth/logout") {
        currentUser=make_unique<Buyer>(1,"Guest Buyer","guest@smartcart.local","Standard");
        return response("{\"loggedIn\":true,\"user\":"+currentUser->toJson()+"}");
    }
    if(method=="POST" && target=="/api/products/add") {
        if(!currentUser || !currentUser->canManageInventory())
            return response("{\"error\":\"Seller account required to add products.\"}","application/json; charset=utf-8",403,"Forbidden");
        int id=intField(body,"id",0);
        string name=stringField(body,"name");
        double price=doubleField(body,"price",0.0);
        if(id<1 || name.empty() || price<=0)
            return response("{\"error\":\"Valid id, name, and positive price are required.\"}","application/json; charset=utf-8",400,"Bad Request");
        Product existing;
        if(catalogue.findById(id,existing))
            return response("{\"error\":\"Product ID already exists in AVL Tree.\"}","application/json; charset=utf-8",409,"Conflict");
        Product p(id,name,price);
        catalogue.addProduct(p);
        return response("{\"product\":"+productJson(p)+"}","application/json; charset=utf-8",201,"Created");
    }
    if(method=="POST" && target=="/api/products/remove") {
        if(!currentUser || !currentUser->canManageInventory())
            return response("{\"error\":\"Seller account required to remove products.\"}","application/json; charset=utf-8",403,"Forbidden");
        int id=intField(body,"id",0);
        Product removed;
        if(!catalogue.removeProduct(id,removed))
            return response("{\"error\":\"Product not found in catalogue.\"}","application/json; charset=utf-8",404,"Not Found");
        cart.erase(remove_if(cart.begin(),cart.end(),[&](const CartLine& x){return x.product.getId()==id;}),cart.end());
        removedProducts.push_back(removed);
        return response("{\"removed\":"+productJson(removed)+",\"removedProducts\":"+productsJson(removedProducts)+"}");
    }
    if(method=="POST" && target=="/api/products/restore") {
        if(!currentUser || !currentUser->canManageInventory())
            return response("{\"error\":\"Seller account required to restore products.\"}","application/json; charset=utf-8",403,"Forbidden");
        int id=intField(body,"id",0);
        auto it=find_if(removedProducts.begin(),removedProducts.end(),[&](const Product& x){return x.getId()==id;});
        if(it==removedProducts.end())
            return response("{\"error\":\"Product not found in removed list.\"}","application/json; charset=utf-8",404,"Not Found");
        Product p=*it;
        removedProducts.erase(it);
        catalogue.addProduct(p);
        return response("{\"restored\":"+productJson(p)+",\"removedProducts\":"+productsJson(removedProducts)+"}");
    }
    if(method=="POST" && target=="/api/cart/add") {
        int id=intField(body,"id"),qty=intField(body,"quantity",1); Product p;
        if(qty<1 || qty>99) return response("{\"error\":\"Quantity must be between 1 and 99\"}","application/json; charset=utf-8",400,"Bad Request");
        if(!catalogue.findById(id,p)) return response("{\"error\":\"Product not found\"}","application/json; charset=utf-8",404,"Not Found");
        auto it=find_if(cart.begin(),cart.end(),[&](const CartLine& x){return x.product.getId()==id;});
        if(it==cart.end()) cart.push_back({p,qty}); else it->quantity+=qty;
        return response(cartJson());
    }
    if(method=="POST" && target=="/api/cart/quantity") {
        int id=intField(body,"id"),qty=intField(body,"quantity"); 
        auto it=find_if(cart.begin(),cart.end(),[&](const CartLine& x){return x.product.getId()==id;});
        if(it==cart.end()) return response("{\"error\":\"Cart item not found\"}","application/json; charset=utf-8",404,"Not Found");
        if(qty<=0) cart.erase(it); else it->quantity=min(qty,99);
        return response(cartJson());
    }
    if(method=="POST" && target=="/api/cart/clear") { cart.clear(); return response(cartJson()); }
    if(method=="POST" && target=="/api/recent") {
        int id=intField(body,"id"); Product p;
        if(!catalogue.findById(id,p)) return response("{\"error\":\"Product not found\"}","application/json; charset=utf-8",404,"Not Found");
        recentStack.push(p); return response(recentJson());
    }
    if(method=="POST" && target=="/api/orders/place") {
        if(!currentUser || !currentUser->canShop())
            return response("{\"error\":\"Buyer account required to place orders. Switch to Buyer in Login.\"}","application/json; charset=utf-8",403,"Forbidden");
        if(cart.empty()) return response("{\"error\":\"Cart is empty\"}","application/json; charset=utf-8",400,"Bad Request");
        double subtotal=0;for(const auto& x:cart)subtotal+=x.product.getPrice()*x.quantity;
        double total=subtotal-currentUser->applyRoleDiscount(subtotal);
        orderQueue.push({nextOrderId++,total,"Queued"});cart.clear();
        return response("{\"orders\":"+ordersJson()+",\"cart\":"+cartJson()+"}");
    }
    if(method=="POST" && target=="/api/orders/process") {
        if(!currentUser || !currentUser->canProcessOrders())
            return response("{\"error\":\"Seller account required to process orders. Switch to Seller in Login.\"}","application/json; charset=utf-8",403,"Forbidden");
        if(orderQueue.empty()) return response("{\"error\":\"No pending orders\"}","application/json; charset=utf-8",400,"Bad Request");
        ApiOrder done=orderQueue.front();orderQueue.pop();
        ostringstream o;o<<"{\"processed\":{\"id\":"<<done.id<<",\"amount\":"<<done.amount<<"},\"orders\":"<<ordersJson()<<"}";
        return response(o.str());
    }
    if(method=="GET" && target=="/" ) {
        ifstream f("frontend/index.html",ios::binary);
        if(!f) return response("Frontend file missing. Run from the SmartCart project folder.","text/plain",500,"Server Error");
        string html((istreambuf_iterator<char>(f)),{});return response(html,"text/html; charset=utf-8");
    }
    if(method=="GET" && target.rfind("/assets/",0)==0) {
        string name=target.substr(8);
        if(name.find("..")!=string::npos || name.find('/')!=string::npos) return response("Forbidden","text/plain",403,"Forbidden");
        ifstream f("frontend/"+name,ios::binary); if(!f)return response("Not found","text/plain",404,"Not Found");
        string data((istreambuf_iterator<char>(f)),{});return response(data,name.size()>3&&name.substr(name.size()-3)==".js"?"application/javascript":"text/css");
    }
    return response("{\"error\":\"Endpoint not found\"}","application/json; charset=utf-8",404,"Not Found");
}
void sendAll(socket_t s,const string& data) {
    size_t sent=0; while(sent<data.size()) {
#ifdef _WIN32
        int n=send(s,data.data()+sent,(int)(data.size()-sent),0);
#else
        ssize_t n=send(s,data.data()+sent,data.size()-sent,0);
#endif
        if(n<=0) break; sent+=(size_t)n;
    }
}
void clientThread(socket_t client) {
    string req; char buf[8192]; int n;
    while((n=(int)recv(client,buf,sizeof(buf),0))>0) {
        req.append(buf,n);
        size_t h=req.find("\r\n\r\n");
        if(h!=string::npos) {
            size_t cl=0,pos=req.find("Content-Length:");
            if(pos!=string::npos && pos<h) {pos+=15;while(pos<h&&req[pos]==' ')++pos;cl=atoi(req.c_str()+pos);}
            if(req.size()>=h+4+cl) break;
        }
        if(req.size()>1000000) break;
    }
    string out=handleRequest(req);sendAll(client,out);CLOSESOCK(client);
}
int main() {
    catalogue.addProduct(Product(205,"Headphones",2000));
    catalogue.addProduct(Product(101,"Laptop",50000));
    catalogue.addProduct(Product(150,"Keyboard",1500));
    catalogue.addProduct(Product(120,"Mouse",700));
    catalogue.addProduct(Product(310,"Smartwatch",3499));
    catalogue.addProduct(Product(275,"Speaker",2499));
    orderQueue.push({1001,5999,"Processing"});
    orderQueue.push({1002,2499,"Queued"});
#ifdef _WIN32
    WSADATA wsa; if(WSAStartup(MAKEWORD(2,2),&wsa)!=0){cerr<<"Winsock startup failed\n";return 1;}
#endif
    socket_t server=socket(AF_INET,SOCK_STREAM,0);
    if(server==INVALID_SOCKET){cerr<<"Could not create server socket\n";return 1;}
    int opt=1;setsockopt(server,SOL_SOCKET,SO_REUSEADDR,(const char*)&opt,sizeof(opt));
    sockaddr_in addr{};addr.sin_family=AF_INET;addr.sin_addr.s_addr=inet_addr("127.0.0.1");addr.sin_port=htons(8765);
    if(bind(server,(sockaddr*)&addr,sizeof(addr))==SOCKET_ERROR || listen(server,16)==SOCKET_ERROR){
        cerr<<"Port 8765 is busy or unavailable. Close the other app and retry.\n";CLOSESOCK(server);return 1;}
    cout<<"SmartCart backend is running at http://127.0.0.1:8765\nPress Ctrl+C to stop.\n";
    while(true){sockaddr_in peer{};
#ifdef _WIN32
        int len=sizeof(peer);
#else
        socklen_t len=sizeof(peer);
#endif
        socket_t client=accept(server,(sockaddr*)&peer,&len);
        if(client==INVALID_SOCKET)continue;
        thread(clientThread,client).detach();
    }
#ifdef _WIN32
    WSACleanup();
#endif
    return 0;
}
