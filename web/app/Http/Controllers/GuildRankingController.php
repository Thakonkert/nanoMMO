<?php

namespace App\Http\Controllers;

use Illuminate\Support\Facades\DB;

class GuildRankingController extends Controller
{
    public function __invoke()
    {
        $guilds = DB::table('guilds as g')
            ->leftJoin('guild_members as gm', 'gm.guild', '=', 'g.id')
            ->leftJoin('players as p', 'p.id', '=', 'gm.player')
            ->select('g.name', 'g.world')
            ->selectRaw('COALESCE(SUM(p.experience), 0) AS experience')
            ->selectRaw('COUNT(p.id) AS member_count')
            ->selectRaw('MAX(CASE WHEN gm.grade = 2 THEN p.name END) AS leader')
            ->groupBy('g.id', 'g.name', 'g.world')
            ->orderByDesc('experience')
            ->orderBy('g.name')
            ->orderBy('g.world')
            ->limit(100)
            ->get();

        return view('guilds', ['guilds' => $guilds]);
    }
}
