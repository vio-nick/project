# Sequence

```mermaid

sequenceDiagram

    actor U as User
    participant W as m_main_wnd(MainWindow)
    participant B as m_box(Fl_Box)
    participant C as m_load_command(LoadCommand<ImageViewModel>*)
    participant VM as m_image_viewmodel(ImageViewModel)
    participant VMT as VM::m_trigger(PropertyTrigger)
    participant M as m_image_model(ImageModel*)
    participant MT as M::m_trigger(PropertyTrigger)

    U ->>+ W : btn_load_cb
    W ->>+ C : exec
    C ->>+ VM : get_image_model
    VM -->>- C : return
    note over C : fetch M
    C ->>+ M : load
    M ->>+ MT : fire
    MT ->>+ VM : on_property_changed
    VM ->>+ M : get_data
    M -->>- VM : return
    note over VM, M : fetch image data
    VM ->> VM : convert_image_data
    VM ->>+ VMT : fire
    VMT ->>+ W : on_property_changed
    W ->>+ B : redraw
    B -->>- W : return
    W -->>- VMT : return
    VMT -->>- VM : return
    VM -->>- MT : return
    MT -->>- M : return
    M -->>- C : return
    C -->>- W : return
    W -->>- U : return

```
