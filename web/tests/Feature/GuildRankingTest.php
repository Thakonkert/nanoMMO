<?php

namespace Tests\Feature;

use Illuminate\Database\Schema\Blueprint;
use Illuminate\Support\Facades\DB;
use Illuminate\Support\Facades\Schema;
use Tests\TestCase;

class GuildRankingTest extends TestCase
{
    protected function setUp(): void
    {
        parent::setUp();

        config(['app.key' => 'base64:'.base64_encode(random_bytes(32))]);

        Schema::create('guilds', function (Blueprint $table) {
            $table->id();
            $table->string('name');
            $table->string('world');
        });

        Schema::create('players', function (Blueprint $table) {
            $table->id();
            $table->string('name');
            $table->unsignedBigInteger('experience');
        });

        Schema::create('guild_members', function (Blueprint $table) {
            $table->unsignedBigInteger('player')->primary();
            $table->unsignedBigInteger('guild');
            $table->unsignedTinyInteger('grade');
        });
    }

    public function test_guilds_are_ranked_by_combined_member_experience(): void
    {
        DB::table('guilds')->insert([
            ['id' => 1, 'name' => 'Wolves', 'world' => 'East'],
            ['id' => 2, 'name' => 'Wolves', 'world' => 'West'],
        ]);

        DB::table('players')->insert([
            ['id' => 1, 'name' => 'Alice', 'experience' => 300],
            ['id' => 2, 'name' => 'Bob', 'experience' => 400],
            ['id' => 3, 'name' => 'Charlie', 'experience' => 500],
        ]);

        DB::table('guild_members')->insert([
            ['player' => 1, 'guild' => 1, 'grade' => 2],
            ['player' => 2, 'guild' => 1, 'grade' => 0],
            ['player' => 3, 'guild' => 2, 'grade' => 2],
        ]);

        $response = $this->get('/guilds');

        $response->assertOk();
        $guilds = $response->viewData('guilds');

        $this->assertCount(2, $guilds);
        $this->assertSame('East', $guilds[0]->world);
        $this->assertEquals(700, $guilds[0]->experience);
        $this->assertSame('Alice', $guilds[0]->leader);
        $this->assertEquals(2, $guilds[0]->member_count);
        $this->assertSame('West', $guilds[1]->world);
        $this->assertEquals(500, $guilds[1]->experience);
        $this->assertSame('Charlie', $guilds[1]->leader);
    }

    public function test_empty_guild_rankings_show_a_message(): void
    {
        $this->get('/guilds')
            ->assertOk()
            ->assertSee('No guilds yet.');
    }
}
