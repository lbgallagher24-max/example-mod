        auto a=ACCENTS[m_active];
        text(m_canvas,"SELECT DIFFICULTY",205,263,.63f);
        text(m_canvas,e.name,205,233,.54f,WHITE,false,355);
        text(m_canvas,"Choose your own rating. This does not change the GD server rating.",205,215,.42f,MUTED,false,360,"chatFont.fnt");
        for(int k=0;k<10;k++) {
            int d=ORDER[k]; bool selected=e.diff==d;
            float x=51.f+(k%5)*77.f, y=164.f-(k/5)*83.f;
            auto n=art(71,72,selected?tint(a):SURFACE,selected?solid(a):BORDER);
            face(n,d,35.5f,44,34);
            text(n,DIFFS[d],35.5f,15,.34f,selected?WHITE:DIFF_COLORS[d],false,65,"chatFont.fnt");
            if(selected) box(n,1,1,69,3,solid(a));
            control(n,x,y,menu_selector(ListPopup::onSelectDifficulty),d);
        }
        button("BACK",205,19,90,24,menu_selector(ListPopup::onBackFromDifficulty));
    }
    void onTab(CCObject* s) { m_active=std::clamp(tag(s),0,1);m_page=0;m_editDifficulty=-1;m_manage=false;Mod::get()->setSavedValue<int>("active",m_active);refresh(); }
    void onManage(CCObject*) { m_manage=!m_manage;refresh(); }
    void onPrev(CCObject*) { --m_page;refresh(); }
    void onNext(CCObject*) { ++m_page;refresh(); }
    void onDifficulty(CCObject* s) { m_editDifficulty=tag(s);refresh(); }
    void onBackFromDifficulty(CCObject*) { m_editDifficulty=-1;refresh(); }
    void onSelectDifficulty(CCObject* s) {
        auto v=loadList(m_active);
        if(m_editDifficulty>=0&&m_editDifficulty<static_cast<int>(v.size())) { v[m_editDifficulty].diff=safeDiff(tag(s));saveList(m_active,v); }
        m_editDifficulty=-1;refresh();
    }
    void move(int from,int delta) {
        auto v=loadList(m_active);int to=from+delta;
        if(from<0||to<0||from>=static_cast<int>(v.size())||to>=static_cast<int>(v.size()))return;
        std::swap(v[from],v[to]);saveList(m_active,v);m_page=to/ROWS;refresh();
    }
    void onUp(CCObject* s) { move(tag(s),-1); }
    void onDown(CCObject* s) { move(tag(s),1); }
    void onDelete(CCObject* s) {
        auto v=loadList(m_active);int i=tag(s),list=m_active;
        if(i<0||i>=static_cast<int>(v.size()))return;
        auto id=v[i].id;
        // Hold a Geode Ref during the confirmation to avoid stale popup pointers.
        auto self=Ref<ListPopup>(this);
        geode::createQuickPopup("Remove from list", "This only removes the ranking. Your actual level will not be deleted.","Cancel","Remove",[self,list,id](auto,bool yes){
            if(!yes)return;auto entries=loadList(list);
            entries.erase(std::remove_if(entries.begin(),entries.end(),[&](auto const& e){return e.id==id;}),entries.end());
            saveList(list,entries);if(self->getParent())self->refresh();
        });
    }
    void onOpen(CCObject* s) {
        auto v=loadList(m_active);int i=tag(s);if(i<0||i>=static_cast<int>(v.size()))return;
        auto e=v[i]; CCScene* scene=nullptr;
        if(local(e)) {
            auto level=resolveLocal(e.name);
            if(!level) { FLAlertLayer::create("Level unavailable","The local level may have been renamed, deleted, or duplicated. Use a unique name and add it again.","OK")->show();return; }
            scene=EditLevelLayer::scene(level);
        } else {
            if(e.id.empty()||e.id.find_first_not_of("0123456789")!=std::string::npos||e.id=="0") { FLAlertLayer::create("Invalid level ID","Remove this entry and add it again from the level page.","OK")->show();return; }
            // SearchType 0 is GD's regular query/ID search. Let the native browser download it.
            if(auto search=GJSearchObject::create(static_cast<SearchType>(0),e.id)) scene=LevelBrowserLayer::scene(search);
        }
        if(scene) CCDirector::sharedDirector()->replaceScene(CCTransitionFade::create(.35f,scene));
    }
public:
    static ListPopup* create() { auto p=new ListPopup();if(p->init()){p->autorelease();return p;}delete p;return nullptr; }
};
} // namespace

class $modify(PersonalListsMenu,MenuLayer) {
    bool init() {
        if(!MenuLayer::init())return false;
        auto b=CCMenuItemSpriteExtra::create(launchArt(),this,menu_selector(PersonalListsMenu::openLists));
        b->setID("my-button"_spr);
        if(auto menu=this->getChildByID("bottom-menu")) {menu->addChild(b);menu->updateLayout();}
        else {auto fallback=CCMenu::create();fallback->setPosition({0,0});this->addChild(fallback,30);fallback->addChild(b);b->setPosition({48,48});}
        return true;
    }
    void openLists(CCObject*) {if(auto p=ListPopup::create())p->show();}
};
class $modify(PersonalListsLocal,EditLevelLayer) {
    bool init(GJGameLevel* level) {
        if(!EditLevelLayer::init(level))return false;
        auto menu=CCMenu::create();menu->setPosition({0,0});this->addChild(menu,30);
        auto add=CCMenuItemSpriteExtra::create(buttonArt("+ LIST",62,23,tint(ACCENTS[0]),solid(ACCENTS[0])),this,menu_selector(PersonalListsLocal::addLevel));
        auto browse=CCMenuItemSpriteExtra::create(buttonArt("MY LISTS",62,23,SURFACE,BORDER),this,menu_selector(PersonalListsLocal::openLists));
        add->setID("add-to-list"_spr);browse->setID("open-personal-lists"_spr);
        auto win=CCDirector::sharedDirector()->getWinSize();
        menu->addChild(add);menu->addChild(browse);
        add->setPosition({win.width-40,win.height-22});browse->setPosition({win.width-109,win.height-22});return true;
    }
    void addLevel(CCObject*) {
        if(!m_level)return;
        auto name=clean(m_level->m_levelName);
        if(resolveLocal(name)!=m_level) {FLAlertLayer::create("Unique name needed","Give this local level a unique name before adding it.","OK")->show();return;}
        showAdd({name,"Local level","local:"+name,10});
    }
    void openLists(CCObject*) {if(auto p=ListPopup::create())p->show();}
};
class $modify(PersonalListsOnline,LevelInfoLayer) {
    bool init(GJGameLevel* level,bool challenge) {
        if(!LevelInfoLayer::init(level,challenge))return false;
        if(!level||level->m_levelID.value()<=0)return true;
        auto b=CCMenuItemSpriteExtra::create(buttonArt("+ LIST",41,29,tint(ACCENTS[1]),solid(ACCENTS[1])),this,menu_selector(PersonalListsOnline::addLevel));
        b->setID("add-to-list"_spr);
        if(auto menu=this->getChildByID("left-side-menu")){menu->addChild(b);menu->updateLayout();}
        else {auto fallback=CCMenu::create();fallback->setPosition({0,0});this->addChild(fallback,30);fallback->addChild(b);auto win=CCDirector::sharedDirector()->getWinSize();b->setPosition({win.width-36,win.height-30});}
        return true;
    }
    void addLevel(CCObject*) {
        if(!m_level||m_level->m_levelID.value()<=0)return;
        showAdd({clean(m_level->m_levelName),clean(m_level->m_creatorName),std::to_string(m_level->m_levelID.value()),10});
    }
};
