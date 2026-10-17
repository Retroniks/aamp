// ----------------------------------------------------------------
// File: sectionjob.h
//
// Copyright (C) Marcus Buretorp
// ----------------------------------------------------------------

#pragma once

#include <framework/base/concurrency/threadpool.h>
#include <framework/audio/mod/replayer/mod_sections.h>

// ----------------------------------------------------------------
// Class:		ASectionJob
// Description:	Finds sections of a song
// ----------------------------------------------------------------
class ASectionJob : public FJob
{
public:
	ASectionJob() : FJob(FJobOwner::CALLER) { }
	~ASectionJob() = default;

	// Find sections
	virtual void operator() () override
	{
		m_Sections.Build(m_pSong);
	}

	// Set song to find the sections of before job is scheduled
	void SetSong(const FModuleSong* pSong) { m_pSong = pSong; }
	// Returns sections once the job is finished
	const FModuleSections& GetSections() const { return m_Sections; }

private:
	FModuleSections m_Sections;
	const FModuleSong* m_pSong = nullptr;
};
