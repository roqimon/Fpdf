#pragma once
#include <oleacc.h>
// Delegate native button accessibility, overriding only the exclusive tool role/state.
class ToolAccessible final:public IAccessible {
    LONG refs_=1;IAccessible* native_=nullptr;HWND hwnd_;
    bool Active()const{int id=GetDlgCtrlID(hwnd_);RECT r{};GetClientRect(g_app.hwndMain,&r);return id==ID_BTN_TEXT?(r.right<Dip(900)||g_app.tool==reader::Tool::Text):id==ID_BTN_HAND_CURSOR?g_app.tool==reader::Tool::Hand:g_app.tool==reader::Tool::Area;}
public:
    explicit ToolAccessible(HWND h,IAccessible* a):native_(a),hwnd_(h){}
    ~ToolAccessible(){native_->Release();}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id,void** p)override{if(!p)return E_POINTER;*p=nullptr;if(id==IID_IUnknown||id==IID_IDispatch||id==IID_IAccessible){*p=static_cast<IAccessible*>(this);AddRef();return S_OK;}return E_NOINTERFACE;}
    ULONG STDMETHODCALLTYPE AddRef()override{return InterlockedIncrement(&refs_);}
    ULONG STDMETHODCALLTYPE Release()override{ULONG n=InterlockedDecrement(&refs_);if(!n)delete this;return n;}
    HRESULT STDMETHODCALLTYPE GetTypeInfoCount(UINT* p)override{return native_->GetTypeInfoCount(p);}
    HRESULT STDMETHODCALLTYPE GetTypeInfo(UINT a,LCID b,ITypeInfo** c)override{return native_->GetTypeInfo(a,b,c);}
    HRESULT STDMETHODCALLTYPE GetIDsOfNames(REFIID a,LPOLESTR* b,UINT c,LCID d,DISPID* e)override{return native_->GetIDsOfNames(a,b,c,d,e);}
    HRESULT STDMETHODCALLTYPE Invoke(DISPID a,REFIID b,LCID c,WORD d,DISPPARAMS* e,VARIANT* f,EXCEPINFO* g,UINT* h)override{return native_->Invoke(a,b,c,d,e,f,g,h);}
    HRESULT STDMETHODCALLTYPE get_accParent(IDispatch** p)override{return native_->get_accParent(p);}
    HRESULT STDMETHODCALLTYPE get_accChildCount(long* p)override{return native_->get_accChildCount(p);}
    HRESULT STDMETHODCALLTYPE get_accChild(VARIANT v,IDispatch** p)override{return native_->get_accChild(v,p);}
    HRESULT STDMETHODCALLTYPE get_accName(VARIANT v,BSTR* p)override{return native_->get_accName(v,p);}
    HRESULT STDMETHODCALLTYPE get_accValue(VARIANT v,BSTR* p)override{return native_->get_accValue(v,p);}
    HRESULT STDMETHODCALLTYPE get_accDescription(VARIANT v,BSTR* p)override{return native_->get_accDescription(v,p);}
    HRESULT STDMETHODCALLTYPE get_accRole(VARIANT v,VARIANT* p)override{HRESULT hr=native_->get_accRole(v,p);if(SUCCEEDED(hr)&&v.vt==VT_I4&&v.lVal==CHILDID_SELF){p->vt=VT_I4;p->lVal=ROLE_SYSTEM_RADIOBUTTON;}return hr;}
    HRESULT STDMETHODCALLTYPE get_accState(VARIANT v,VARIANT* p)override{HRESULT hr=native_->get_accState(v,p);if(SUCCEEDED(hr)&&v.vt==VT_I4&&v.lVal==CHILDID_SELF&&p->vt==VT_I4){if(Active())p->lVal|=STATE_SYSTEM_CHECKED;else p->lVal&=~STATE_SYSTEM_CHECKED;}return hr;}
    HRESULT STDMETHODCALLTYPE get_accHelp(VARIANT v,BSTR* p)override{return native_->get_accHelp(v,p);}
    HRESULT STDMETHODCALLTYPE get_accHelpTopic(BSTR* p,VARIANT v,long* n)override{return native_->get_accHelpTopic(p,v,n);}
    HRESULT STDMETHODCALLTYPE get_accKeyboardShortcut(VARIANT v,BSTR* p)override{return native_->get_accKeyboardShortcut(v,p);}
    HRESULT STDMETHODCALLTYPE get_accFocus(VARIANT* p)override{return native_->get_accFocus(p);}
    HRESULT STDMETHODCALLTYPE get_accSelection(VARIANT* p)override{return native_->get_accSelection(p);}
    HRESULT STDMETHODCALLTYPE get_accDefaultAction(VARIANT v,BSTR* p)override{return native_->get_accDefaultAction(v,p);}
    HRESULT STDMETHODCALLTYPE accSelect(long a,VARIANT v)override{return native_->accSelect(a,v);}
    HRESULT STDMETHODCALLTYPE accLocation(long* a,long* b,long* c,long* d,VARIANT v)override{return native_->accLocation(a,b,c,d,v);}
    HRESULT STDMETHODCALLTYPE accNavigate(long a,VARIANT v,VARIANT* p)override{return native_->accNavigate(a,v,p);}
    HRESULT STDMETHODCALLTYPE accHitTest(long a,long b,VARIANT* p)override{return native_->accHitTest(a,b,p);}
    HRESULT STDMETHODCALLTYPE accDoDefaultAction(VARIANT v)override{return native_->accDoDefaultAction(v);}
    HRESULT STDMETHODCALLTYPE put_accName(VARIANT v,BSTR p)override{return native_->put_accName(v,p);}
    HRESULT STDMETHODCALLTYPE put_accValue(VARIANT v,BSTR p)override{return native_->put_accValue(v,p);}
};
static LRESULT ToolAccessibleObject(HWND hwnd,WPARAM w){IAccessible* native=nullptr;if(FAILED(CreateStdAccessibleObject(hwnd,OBJID_CLIENT,IID_IAccessible,(void**)&native)))return 0;auto* object=new ToolAccessible(hwnd,native);LRESULT result=LresultFromObject(IID_IAccessible,w,object);object->Release();return result;}
