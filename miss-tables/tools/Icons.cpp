// miss-tables-icons : sort en SVG les vignettes des reglages, pour le manuel
// (SPEC.md, « Slice 8 », export vers le manuel). Le dessin est celui des
// ecrans (engine/Icons) : une image du manuel n'est jamais refaite a la main.
//
//   miss-tables-icons <liste.txt>
//
// La liste donne une image par ligne ; les chemins partent de son dossier :
//
//   <sortie.svg> <patch.json> <cible> [reglage=valeur ...]
//
// cible : le nom d'un reglage (op1.position) pour une case seule, ou
// page:<MODULE> (page:OP1, page:FILTER1, page:LFO1...) pour la planche de
// 8 cases. reglage=valeur force une valeur du patch pour cette image (nombre,
// ou nom d'une valeur a choix). Lignes vides et lignes en # ignorees.
// Rejouer la liste reecrit les memes fichiers a l'octet pres.

#include "engine/Icons.h"
#include "host/Facade.h"
#include "engine/Source.h"

#include <cstdio>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace
{
    using namespace misstables;
    using screen::Screen;

    class ListError : public std::runtime_error
    {
    public:
        using std::runtime_error::runtime_error;
    };

    constexpr int pixel = 4;  // cote d'un pixel de l'ecran, en unites du SVG
    constexpr int margin = 8; // bord, en unites du SVG

    // Les pixels allumes de la zone (w x h) des ecrans mis cote a cote : un
    // rectangle par suite de pixels d'une ligne, aux couleurs du manuel.
    // shrink : division de la taille affichee (2 pour une planche).
    std::string svg(const std::vector<const Screen*>& screens, int w, int h, int shrink)
    {
        const int fullW = w * pixel + 2 * margin;
        const int fullH = h * pixel + 2 * margin;
        std::ostringstream out;
        out << "<svg xmlns=\"http://www.w3.org/2000/svg\" viewBox=\"0 0 " << fullW << ' ' << fullH << "\" width=\"" << fullW / shrink << "\" height=\"" << fullH / shrink
            << "\" shape-rendering=\"crispEdges\">\n";
        out << "<rect width=\"" << fullW << "\" height=\"" << fullH << "\" rx=\"10\" fill=\"#fbfaf7\"/>\n<g fill=\"#222\">\n";
        const auto lit = [&](int x, int y)
        {
            int at = x;
            for (const Screen* s : screens)
            {
                if (at < s->columns())
                    return s->get(at, y);
                at -= s->columns();
            }
            return false;
        };
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w;)
            {
                if (!lit(x, y))
                {
                    ++x;
                    continue;
                }
                int run = 1;
                while (x + run < w && lit(x + run, y))
                    ++run;
                out << "<rect x=\"" << margin + x * pixel << "\" y=\"" << margin + y * pixel << "\" width=\"" << run * pixel << "\" height=\"" << pixel << "\"/>\n";
                x += run;
            }
        out << "</g>\n</svg>\n";
        return out.str();
    }

    void force(Patch& patch, const std::string& setting)
    {
        const auto equals = setting.find('=');
        if (equals == std::string::npos)
            throw ListError("reglage force mal forme (attendu nom=valeur) : " + setting);
        const std::string name = setting.substr(0, equals);
        const std::string text = setting.substr(equals + 1);
        int id = findParam(name);
        // Case de la source, par son rang (source.m7) ou par son nom dans le modele du patch (source.det).
        if (id < 0 && name.rfind("source.", 0) == 0)
            if (const int index = srccase::find(sourceInfo(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)])), name.substr(7)); index >= 0)
                id = param::ofSourceCase(index);
        if (id < 0)
            throw ListError("reglage inconnu : " + name);
        const ParamInfo& info = paramTable()[static_cast<std::size_t>(id)];
        float v = 0.0f;
        bool found = false;
        for (std::size_t i = 0; i < info.values.size(); ++i)
            if (info.values[i] == text)
            {
                v = static_cast<float>(i);
                found = true;
            }
        if (!found)
        {
            std::size_t used = 0;
            try
            {
                v = std::stof(text, &used);
            }
            catch (const std::exception&)
            {
                used = 0;
            }
            if (used != text.size() || text.empty())
                throw ListError("valeur illisible pour " + name + " : " + text);
        }
        if (v < info.min || v > info.max)
            throw ListError("valeur hors plage pour " + name + " : " + text);
        patch.params[static_cast<std::size_t>(id)] = v;
    }

    std::string render(const Patch& patch, const std::string& target)
    {
        if (target.rfind("page:", 0) == 0)
        {
            // page:SRC1 a page:SRC4 : la page de ce rang du module SRC pour le
            // modele du patch (une machine en a jusqu'a 4 avant la page commune).
            // page:SRC : la page commune de ce modele. Les pages de SRC portent
            // leurs points de page (slice 13.B).
            const icon::Page* page = nullptr;
            icon::Marks marks;
            if (target.size() == 9 && target.rfind("page:SRC", 0) == 0 && target[8] >= '1' && target[8] <= '4')
            {
                const auto& all = icon::sourcePages(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)]));
                const auto rank = static_cast<std::size_t>(target[8] - '1');
                page = rank == 0 || rank + 1 < all.size() ? all[rank] : nullptr;
                marks = {static_cast<int>(all.size()), static_cast<int>(rank), -1};
            }
            else if (target == "page:SRC")
            {
                const auto& all = icon::sourcePages(static_cast<int>(patch.params[static_cast<std::size_t>(param::srcModel)]));
                page = all.back();
                marks = {static_cast<int>(all.size()), static_cast<int>(all.size()) - 1, -1};
            }
            else
                page = icon::findPage(target.substr(5));
            if (page == nullptr)
                throw ListError("page inconnue : " + target);
            // Les autres modules portent aussi leurs points de page (slices
            // 14.A et 14.E) : ceux de la facade, arrivee sur cette page.
            if (target.rfind("page:SRC", 0) != 0)
            {
                host::Facade facade;
                facade.follow(patch);
                for (int m = 0; m < facade.moduleCount() && marks.pages == 0; ++m, facade.stepModule(1))
                    for (int p = 0; p < 8 && marks.pages == 0; ++p, facade.stepPage(1))
                        if (&facade.page() == page)
                            marks = facade.marks();
            }
            Screen left(Screen::maxWidth);
            Screen right(Screen::maxWidth);
            icon::drawPage(left, right, *page, patch, nullptr, marks);
            return svg({&left, &right}, 2 * Screen::maxWidth, Screen::height, 2);
        }
        const int id = findParam(target);
        if (id < 0)
            throw ListError("cible inconnue (ni reglage, ni page:MODULE) : " + target);
        // Nom de la case : celui de la page qui porte ce reglage, sinon la fin du nom.
        std::string name = target.substr(target.rfind('.') + 1);
        for (const icon::Page& page : icon::pages())
            for (std::size_t i = 0; i < page.ids.size(); ++i)
                if (page.ids[i] == id)
                    name = std::string(page.names[i]);
        for (char& c : name)
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        Screen s;
        icon::drawCase(s, (icon::caseWidth - icon::width) / 2, 0, id, name, patch);
        return svg({&s}, icon::caseWidth, icon::caseHeight, 1);
    }

    int run(const std::filesystem::path& list)
    {
        std::ifstream in(list);
        if (!in)
            throw ListError("liste illisible : " + list.string());
        const std::filesystem::path folder = list.parent_path();
        std::string line;
        int count = 0;
        for (int number = 1; std::getline(in, line); ++number)
        {
            std::istringstream words(line);
            std::string output, patchFile, target;
            if (!(words >> output) || output[0] == '#')
                continue;
            try
            {
                if (!(words >> patchFile >> target))
                    throw ListError("attendu : <sortie.svg> <patch.json> <cible> [reglage=valeur ...]");
                Patch patch = loadPatchFile(folder / patchFile);
                for (std::string setting; words >> setting;)
                    force(patch, setting);
                const std::string image = render(patch, target);
                std::ofstream file(folder / output, std::ios::binary);
                file << image;
                if (!file)
                    throw ListError("ecriture impossible : " + (folder / output).string());
                ++count;
            }
            catch (const std::exception& e)
            {
                throw ListError(list.string() + ":" + std::to_string(number) + " : " + e.what());
            }
        }
        return count;
    }
}

int main(int argc, char** argv)
{
    if (argc != 2)
    {
        std::fprintf(stderr, "usage : miss-tables-icons <liste.txt>\n");
        return 2;
    }
    try
    {
        std::printf("%d images ecrites\n", run(argv[1]));
        return 0;
    }
    catch (const std::exception& e)
    {
        std::fprintf(stderr, "%s\n", e.what());
        return 1;
    }
}
